#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>

/* ---------------------------------------------------------------------- */
/*                         Test configuration variables                   */
/* ---------------------------------------------------------------------- */

#define TELEMETRY_QUEUE_SIZE 50
#define TELEMETRY_SAMPLE_INTERVAL_MS 2000u //2seconds     "u" means "unsigned int"
#define CONSUMER_INTERVAL_MS 100u //

/* Change these for different stress test legnths. */
#define BASIC_FILL_SAMPLES 50u
#define OVERFLOW_TEST_SAMPLES 75u

typedef struct {

    uint8_t  version; //Useful for iteration purposes for different message payloads with different compositions of data
    uint8_t  message_type;
    uint32_t packet_number; //userful to decode to know which packet was lost....Maybe add feature where you 
                                //would call from the central server to resend the packet.
                                //HIGHLY PROBABLY TO BE COMPLETELY UNNECESSARY AS WIREPAS MOST LIKELY HANDLES DROPPED PACKETS
                                //32 bit int large enough for 200+ years of operation for sampling every 2 seconds.
    uint32_t timestamp_ms;

    //BME680 sensor data
    int32_t temperature_mC;
    uint32_t pressure_Pa;
    uint32_t humidity_centi_percentage; //so 52.37% --> 5237
    uint32_t gas_resistance_ohm;

    //nPM1300 sensor data
    int32_t battery_mV;
    int32_t battery_mA;
    int32_t battery_temperature_centi_celsius;

} telemetry_sensor_sample;

static uint32_t fake_packet_number = 0;

//initialize the array
static telemetry_sensor_sample telemetry_queue[TELEMETRY_QUEUE_SIZE];

static uint8_t queue_head = 0;
static uint8_t queue_tail = 0;
static uint8_t queue_total_count = 0;


/* ---------------------------------------------------------------------- */
/* Forward declarations                                                   */
/* ---------------------------------------------------------------------- */

static bool telemetry_queue_push(const telemetry_sensor_sample *sample);
static void telemetry_queue_pop(void);
static bool telemetry_queue_peek(telemetry_sensor_sample *sample);
static bool wirepas_send(const telemetry_sensor_sample *sample);


/* ---------------------------------------------------------------------- */
/* CONSUMER: The Dedicated Networking Thread (Send telemetry payload)     */
/* ---------------------------------------------------------------------- */
static uint32_t consumer_task(void)
{
    telemetry_sensor_sample packet_to_send; //create a struct 

    if (!telemetry_queue_peek(&packet_to_send)) //If there is nothing in the queue. Returns FALSE. 
    {printf("[CONSUMER] Nothing in the queue to send\n");
        return CONSUMER_INTERVAL_MS;      
}

    printf("[CONSUMER] Oldest packet is %lu\n",
        (unsigned long)packet_to_send.packet_number);

    if (wirepas_send(&packet_to_send)) { //pass the data to wirepas_send and see if it sucessfully sends or not. 
        telemetry_queue_pop();
        printf("[CONSUMER] Send succeeded -> packet removed from queue.\n");
    } else {
        printf("[CONSUMER] Send failed -> packet REMAINS in queue for retry.\n");
    }

    return CONSUMER_INTERVAL_MS;

}

/* ---------------------------------------------------------------------- */
/* PRODUCER: The timer based sampler (creates telemetry)                  */
/* ---------------------------------------------------------------------- */
static telemetry_sensor_sample generate_fake_sample(void) //Since the sampling of the sensor will be it's own function, this is a good placeholder to testing. 
{
    telemetry_sensor_sample sample;

    fake_packet_number++;

    sample.version = 1;
    sample.message_type = 1;
    sample.packet_number = (uint32_t)fake_packet_number;
    sample.timestamp_ms = (uint32_t)fake_packet_number * TELEMETRY_SAMPLE_INTERVAL_MS; 

    sample.temperature_mC = 1000 + (int32_t)fake_packet_number;
    sample.pressure_Pa = 1000 + (uint32_t)fake_packet_number;
    sample.humidity_centi_percentage = 1000 + (uint32_t)fake_packet_number;
    sample.gas_resistance_ohm = 1000 + (uint32_t)fake_packet_number;

    sample.battery_mV = 1000 + (int32_t)fake_packet_number;
    sample.battery_mA = 1000 + (int32_t)fake_packet_number;
    sample.battery_temperature_centi_celsius = 1000 + (int32_t)fake_packet_number;

    return sample;
}

static uint32_t producer_task(void)
{
    telemetry_sensor_sample sample = generate_fake_sample();
    bool pushed = telemetry_queue_push(&sample);

    printf("[PRODUCER] packet %-3lu -> %s (count=%u/%u)\n", //%-3lu maps to sample.packet_number. %s maps toe pushed ?. %u/%u maps to queue_total_count/TEMELTRY_QUEUE_SIZE
           (unsigned long)sample.packet_number,
           pushed ? "QUEUED" : "DROPPED: QUEUE FULL",
           (unsigned)queue_total_count,
           TELEMETRY_QUEUE_SIZE);

    return TELEMETRY_SAMPLE_INTERVAL_MS;}

/* ---------------------------------------------------------------------- */
/*                             QUEUE (FIFO)                               */
/* ---------------------------------------------------------------------- */

static void telemetry_queue_reset(void)
{
    queue_head = 0;
    queue_tail = 0;
    queue_total_count = 0;
    memset(telemetry_queue, 0, sizeof(telemetry_queue)); //Zeroes out the entire telemetry queue array
}


/*Define push function*/
static bool telemetry_queue_push(const telemetry_sensor_sample *sample){ //*sample is a pointer to telemetry_sensor_sample
    if (queue_total_count >= TELEMETRY_QUEUE_SIZE){
        //queue is full, so drop the newest incoming sample
        return false;
    }

    telemetry_queue[queue_head] = *sample; //writes the entire struct into the array
    queue_head++;
    
    if (queue_head >= TELEMETRY_QUEUE_SIZE){
        queue_head = 0;    //loops around the array. Position 0 -> 49 -> 0
    }

    queue_total_count++;

    return true;
}


/*Define pop function*/
static void telemetry_queue_pop(void){

    if (queue_total_count == 0){
        return; //if queue is empty. Do nothing
    }
    queue_tail++;

    if (queue_tail >= TELEMETRY_QUEUE_SIZE){
        queue_tail = 0; //loops back to first position. 0 -> 49 -> 0 
    }
    queue_total_count--;
}


/*Define peek function   mostly used for testing purposes.*/

static bool telemetry_queue_peek(telemetry_sensor_sample *sample){
    if (queue_total_count == 0){return false;} //if there is nothing in the queue, there is nothing to look at
    *sample = telemetry_queue[queue_tail];


    printf("PEEK: tail=%u, head=%u count=%u, packet=%lu\n",
       queue_tail,
       queue_head,
       queue_total_count,
       (unsigned long)sample->packet_number);

    //printf("Peeked packet number: %lu\n",
    //       (unsigned long)sample->packet_number);

    return true;

}

//Print out the variables describing the array for debugging. 
static void print_queue_state(const char *label)
{
    printf("%-30s head=%2u tail=%2u count=%2u\n",
           label,
           (unsigned)queue_head,
           (unsigned)queue_tail,
           (unsigned)queue_total_count);
}

//Print out the entire struct to verify contents. 
static void print_sample(const char *label,
                         const telemetry_sensor_sample *sample)
{
    printf("%s packet=%lu timestamp=%lu temp=%ldmC pressure=%luPa "
           "humidity=%lu/100%% gas=%luohm batt=%ldmV current=%ldmA batt_temp=%ld/100C\n",
           label,
           (unsigned long)sample->packet_number,
           (unsigned long)sample->timestamp_ms,
           (long)sample->temperature_mC,
           (unsigned long)sample->pressure_Pa,
           (unsigned long)sample->humidity_centi_percentage,
           (unsigned long)sample->gas_resistance_ohm,
           (long)sample->battery_mV,
           (long)sample->battery_mA,
           (long)sample->battery_temperature_centi_celsius);
}




/*------------------------------------------------------------------*/
/*Fake wirepas_send function*/
/*------------------------------------------------------------------*/
static bool fake_send_success = true;

static void simulate_send_success(void)
{
    fake_send_success = true;
}

static void simulate_send_failure(void)
{
    fake_send_success = false;
}

/* Later, replace the INSIDE of this function with the actual Wirepas API. */
static bool wirepas_send(const telemetry_sensor_sample *sample)
{
    printf("[SEND] Trying packet %-3lu -> %s\n",
           (unsigned long)sample->packet_number,
           fake_send_success ? "SUCCESS" : "FAILURE");

    return fake_send_success;
}

//Function to print out the entire array
static void print_entire_array(void)
{
    printf("\n========== ENTIRE TELEMETRY ARRAY ==========\n");

    for (uint8_t i = 0; i < TELEMETRY_QUEUE_SIZE; i++) {

        printf("[%02u] ", (unsigned)i);
        print_sample("", &telemetry_queue[i]);
    }

    printf("============================================\n");
}

//Function to print the entire array in bytes in hexadecimal
static void print_entire_array_raw_bytes(void)
{
    printf("\n========== RAW TELEMETRY ARRAY BYTES ==========\n");

    for (uint8_t i = 0; i < TELEMETRY_QUEUE_SIZE; i++) {

        /* Treat this struct as a sequence of individual bytes */
        const uint8_t *bytes =
            (const uint8_t *)&telemetry_queue[i];

        printf("[%02u] ", (unsigned)i);

        for (size_t byte = 0;
             byte < sizeof(telemetry_sensor_sample);
             byte++) {

            printf("%02X ", bytes[byte]);
        }

        printf("\n");
    }

    printf("Struct size: %zu bytes\n",
           sizeof(telemetry_sensor_sample));

    printf("================================================\n");
}



/*Test helper functions*/

static void reset_test_environment(void){
    telemetry_queue_reset();
    fake_packet_number = 0;
    simulate_send_success();
}
//TEST 1: Fill the entire array and test if peek function works. 
static void test_fill_and_peek(void){
    telemetry_sensor_sample oldest;
    reset_test_environment();

    printf("Test 1: Generate %u samples. Fill out the entire array and then test peek\n", BASIC_FILL_SAMPLES);
    printf("------------------------------------------------------------------------\n");

    for (uint32_t i =0; i < BASIC_FILL_SAMPLES; i++) {
        producer_task(); //call producer_task 50 times to fill out entirely of array
    }
        print_queue_state("After producer loop, now test peek function");

    if (telemetry_queue_peek(&oldest)) { //will print out that tail, count and packet_number
        print_sample("[PEEK]", &oldest); //print the data at the address &oldest
        printf("Expected oldest packet: 1\n");
    } else {
        printf("ERROR: peek unexpectedly failed.\n");
    }
}


//TEST 2: Test if pop function work properly. And if the FIFO architecture is working properly

static void test_pop_fifo_order(void)
{
    telemetry_sensor_sample sample;

    printf("TEST 2: Pop and prove FIFO order\n");
    printf("============================================================\n");

    reset_test_environment();

    for (uint32_t i = 0; i < 5; i++) {//Produce 5 samples. Tail should be 0, head should be at 5. Number of packets should be at 5
        producer_task();
    }

    telemetry_queue_peek(&sample);
    printf("Before pop: ");
    print_sample("", &sample);

    telemetry_queue_pop();

    telemetry_queue_peek(&sample);
    printf("After one pop, oldest should be packet 2: ");
    print_sample("", &sample);

    printf("Eject remaining packets:\n");
    while (telemetry_queue_peek(&sample)) {//while there are still samples within the array
        printf("  pop packet %lu\n", (unsigned long)sample.packet_number);
        telemetry_queue_pop();
    }

    print_queue_state("After draining queue");
}


//TEST 3: Check if the overflow is functioning. Drop the NEWEST sample struct. 
static void test_overflow_drop_newest(void)
{
    reset_test_environment();

    telemetry_sensor_sample oldest;
    uint32_t accepted = 0;
    uint32_t dropped = 0;

    printf("TEST 3: Generate %u samples into a %u-entry queue\n",
           OVERFLOW_TEST_SAMPLES, TELEMETRY_QUEUE_SIZE);
    printf("============================================================\n");

    for (uint32_t i = 0; i < OVERFLOW_TEST_SAMPLES; i++) {
        telemetry_sensor_sample sample = generate_fake_sample();

        if (telemetry_queue_push(&sample)) {//if there is space in the array. Accept it. Else, drop it. 
            accepted++;
        } else {
            dropped++;
        }
    }

    printf("Accepted = %lu, Dropped = %lu\n", //print how many payloads were accepted and how many wre dropped
           (unsigned long)accepted,
           (unsigned long)dropped);
    print_queue_state("After overflow test");

    if (telemetry_queue_peek(&oldest)) {
        printf("Oldest retained packet = %lu (expected 1)\n",
               (unsigned long)oldest.packet_number);
    }

    printf("Expected: accepted=50, dropped=50, count=50.\n");
}

//TEST 4: Test if the consumer function works. 
static void test_consumer_success_and_failure(void)
{
    telemetry_sensor_sample oldest;

    printf("TEST 4: Consumer success/failure and retry behavior\n");
    printf("============================================================\n");

    reset_test_environment();

    for (uint32_t i = 0; i < 3; i++) {
        producer_task();
    }

    print_queue_state("Consumer test: First attempt (Fail simulation)\n");

    /* First attempt fails: packet 1 MUST remain queued. */
    simulate_send_failure();
    consumer_task();
    print_queue_state("After failed send\n");


    telemetry_queue_peek(&oldest);
    printf("After failure, oldest packet = %lu (expected 1)\n",
           (unsigned long)oldest.packet_number);
    print_sample("", &oldest);

    print_queue_state("Consumer test: Second attempt (Successful simulation)\n");

    /* Next attempt succeeds: packet 1 can now be popped. */
    simulate_send_success();
    consumer_task();
    print_queue_state("After retry succeeds\n");

    telemetry_queue_peek(&oldest);
    printf("After successful retry, oldest packet = %lu (expected 2)\n",
           (unsigned long)oldest.packet_number);
    print_sample("", &oldest);
    

    /* Send remaining packets successfully. */
    consumer_task();
    telemetry_queue_peek(&oldest);
    print_sample("", &oldest);

    consumer_task();
    telemetry_queue_peek(&oldest);
    print_sample("", &oldest);

    consumer_task(); /* one extra call proves empty queue is safe */
    telemetry_queue_peek(&oldest);

}

//Test 5: Wraparound capability
static void test_wraparound(void)
{
    telemetry_sensor_sample oldest;

    printf("TEST 5: Circular buffer wraparound\n");
    printf("============================================================\n");

    reset_test_environment();

    /* Fill array with 50 entries. Tail at 0, Head at 49 */
    for (uint32_t i = 0; i < TELEMETRY_QUEUE_SIZE; i++) {
        telemetry_sensor_sample sample = generate_fake_sample();
        telemetry_queue_push(&sample);
    }

    /* Remove 10 entries, making queue_tail move to index 10. Queue head should still be at 49*/
    for (uint32_t i = 0; i < 10; i++) {
        telemetry_queue_pop();
    }

    /* Add 10 new entries. queue_head must wrap from 0 through 9. Tail should still be at index 10 */
    for (uint32_t i = 0; i < 10; i++) {
        telemetry_sensor_sample sample = generate_fake_sample();
        telemetry_queue_push(&sample);
    }

    print_queue_state("After wraparound operations");

    telemetry_queue_peek(&oldest);
    printf("Oldest packet after removing 1..10 should be 11: %lu\n",
           (unsigned long)oldest.packet_number);

    printf("Expected state: head=10, tail=10, count=50.\n");
    //print_entire_array();
    print_entire_array_raw_bytes();
}
int main(void)
{
    printf("Telemetry queue / producer / consumer test\n");

    //test_fill_and_peek();
    //test_pop_fifo_order();
    //test_overflow_drop_newest();
    //test_consumer_success_and_failure();
    test_wraparound();

    return 0;
}


