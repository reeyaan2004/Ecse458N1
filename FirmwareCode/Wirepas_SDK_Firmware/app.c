/* Copyright 2017 Wirepas Ltd. All Rights Reserved.
 *
 * See file LICENSE.txt for full license details.
 */

/*
 * \file    app.c
 * \brief   This file is a template for writing a custom application
 */

#include <stdlib.h>

#include "api.h"
#include "node_configuration.h"
#include "shared_data.h"
#include "app_scheduler.h"

//------------------------added #includes------------------------------//
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
//---------------------------------------------------------------------//



#define DEBUG_LOG_MODULE_NAME "CUSTOM_APP"
/** To activate logs, configure the following line with "LVL_INFO". */
#define DEBUG_LOG_MAX_LEVEL LVL_NOLOG

#include "debug_log.h"

/** Period to send data */
#define DEFAULT_PERIOD_S    10
#define DEFAULT_PERIOD_MS   (DEFAULT_PERIOD_S*1000)

/** Time needed to execute the periodic work, in us */
#define EXECUTION_TIME_US 500

/** Endpoint to change the sending period value */
#define SET_PERIOD_EP  10

#define DATA_EP 1


/******************************************************************************************** */
/* ---------------------------------------------------------------------- */
/*                  CODE ADDED ON TOP OF WIREPAS' PROVIDED                */
/* ---------------------------------------------------------------------- */
/******************************************************************************************** */

//defines for the queue, consumer, producer
#define TELEMETRY_QUEUE_SIZE 50
#define TELEMETRY_SAMPLE_INTERVAL_MS 2000u //2seconds     "u" means "unsigned int"
#define CONSUMER_INTERVAL_MS 100u //





/* Define the Data Structure */
typedef struct {

    uint8_t  version; //Useful for iteration purposes for different message payloads
    uint8_t  message_type;
    uint32_t packet_nunmber; //userful to decode to know which packet was lost....Maybe add feature where you 
                                //would call from the central server to resend the packet.
                                //HIGHLY PROBABLY TO BE COMPLETELY UNNECESSARY AS WIREPAS MOST LIKELY HANDLES DROPPED PACKETS
                                //32 bit int large enough for 200+ years of operation for sampling every 2 seconds.
    uint32_t timestamp_ms;

    //BME680 sensor data
    int32_t temperatrue_mC;
    uint32_t pressure_Pa;
    uint32_t humidity_centi_percentage; //so 52.37% --> 5237
    uint32_t gas_resistance_ohm;

    //nPM1300 sensor data
    int32_t battery_mV;
    int32_t battery_mA;
    int32_t battery_temperature_centi_celcius;

} telemetry_sensor_sample;

//queue state variables
static uint32_t packet_number = 0;

static telemetry_sensor_sample telemetry_queue[TELEMETRY_QUEUE_SIZE]; //creates the array

static uint8_t queue_head = 0;
static uint8_t queue_tail = 0;
static uint8_t queue_total_count = 0;


/* ---------------------------------------------------------------------- */
/* Forward declarations                                                   */
/* ---------------------------------------------------------------------- */

static bool telemetry_queue_push(const telemetry_sensor_sample *sample);
static void telemetry_queue_pop(void);
static bool telemetry_queue_peek(telemetry_sensor_sample *sample);
static bool wirepas_send(const telemetry_sensor_sample *sample); //////////////////////////////////////DOES EXIST YET!!!!!!!!!!!!

/* ---------------------------------------------------------------------- */
/* PRODUCER: The Strict Timer-Based Sampler (Creates telemetry)           */
/* ---------------------------------------------------------------------- */
static telemetry_sensor_sample get_sample(void) //TODO TODO TODO TODO TODO TODO WITH THE ACTUAL SENSOR SAMPLING IMPLEMENTATIO
{
    telemetry_sensor_sample sample;

    packet_number++;

    sample.version = 1;
    sample.message_type = 1;
    sample.packet_number = (uint32_t)packet_number;
    sample.timestamp_ms = (uint32_t)packet_number * TELEMETRY_SAMPLE_INTERVAL_MS; 

    sample.temperature_mC = 1000 + (int32_t)packet_number;
    sample.pressure_Pa = 1000 + (uint32_t)packet_number;
    sample.humidity_centi_percentage = 1000 + (uint32_t)packet_number;
    sample.gas_resistance_ohm = 1000 + (uint32_t)packet_number;

    sample.battery_mV = 1000 + (int32_t)packet_number;
    sample.battery_mA = 1000 + (int32_t)packet_number;
    sample.battery_temperature_centi_celsius = 1000 + (int32_t)packet_number;

    return sample;
}

static uint32_t producer_task(void)
{
    telemetry_sensor_sample sample = get_sample();
    bool pushed = telemetry_queue_push(&sample);

    printf("[PRODUCER] packet %-3lu -> %s (count=%u/%u)\n", //%-3lu maps to sample.packet_number. %s maps toe pushed ?. %u/%u maps to queue_total_count/TEMELTRY_QUEUE_SIZE
           (unsigned long)sample.packet_number,
           pushed ? "QUEUED" : "DROPPED: QUEUE FULL",
           (unsigned)queue_total_count,
           TELEMETRY_QUEUE_SIZE);

    return TELEMETRY_SAMPLE_INTERVAL_MS;}


/* ---------------------------------------------------------------------- */
/* CONSUMER: The Dedicated Networking Thread (Send telemetry payload)     */
/* ---------------------------------------------------------------------- */
static uint32_t consumer_task(void)
{
    telemetry_sensor_sample packet_to_send;

    if (!telemetry_queue_peek(&packet_to_send)) //If there is nothing in the queue. Returns and exit. 
    {printf("[CONSUMER] Nothing in the queue to send\n");
        return CONSUMER_INTERVAL_MS;      
    }


    if (wirepas_send(&packet_to_send)) { //pass the data to wirepas_send and see if it sucessfully sends or not. 
                                        // if it does succeed, then pop, if not, then don't pop
        telemetry_queue_pop();
        printf("[CONSUMER] Send succeeded -> packet removed from queue.\n");
    } else {
        printf("[CONSUMER] Send failed -> packet REMAINS in queue for retry.\n");
    }

    return CONSUMER_INTERVAL_MS;
}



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

//-----------------------------------------------------------//
//                   Helper functions                        //
//-----------------------------------------------------------//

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


static void print_entire_array(void) //function to print out the entire array
{
    printf("\n========== ENTIRE TELEMETRY ARRAY ==========\n");

    for (uint8_t i = 0; i < TELEMETRY_QUEUE_SIZE; i++) {

        printf("[%02u] ", (unsigned)i);
        print_sample("", &telemetry_queue[i]);
    }

    printf("============================================\n");
}


static void print_entire_array_raw_bytes(void)
{
    printf("\n========== RAW TELEMETRY ARRAY BYTES ==========\n");

    for (uint8_t i = 0; i < TELEMETRY_QUEUE_SIZE; i++) {

        /* Treat this struct as a sequence of individual bytes */
        const uint8_t *bytes = //bytes holds the address of where those bytes live. Pointer
            (const uint8_t *)&telemetry_queue[i]; //cast the pointer &telemetry_queue[i] to (const uint8_t) causes it to output the raw bytes. Reads raw memory

        printf("[%02u] ", (unsigned)i); //prints the index of the current array element

        for (size_t byte = 0; byte < sizeof(telemetry_sensor_sample); byte++) { //read each byte of the telemetry_sensor_sample in memory

            printf("%02X ", bytes[byte]);
        }

        printf("\n");
    }

    printf("Struct size: %zu bytes\n", //prints the expected number of bytes
           sizeof(telemetry_sensor_sample));

    printf("================================================\n");
}

//PROBABLY DON'T NEED BUT HERE FOR REMINDER
/*Define peek function*/  //DONE
/*Define empty function*/   //NOT DONE
//bool telemetry_queue_peek(something_here);
//bool telemetry_queue_empty(void);




//TODO: Implement peek                                            DONE
//TODO: get the sampling working
//TODO: Get the data into a payload. 
//TODO: Get the data printed to terminal/over UART
//TODO: Sample the data every 2 seconds and push into the array. 

//TODO: Define wirepas_send        After getting the sensor sampling working
//TODO: make sure that App_init is properly configures





































/** Period to send measurements, in ms */
static uint32_t period_ms;

typedef struct __attribute__((packed))
{
    /** periodic message interval in milliseconds */
    uint32_t period_ms;
} payload_periodic_t;

/**
 * @brief   Task to send periodic message.
 * @return  next period
 */

static uint32_t send_data_task(void)
{
    static uint32_t id = 0; // Value to send

    // Create a data packet to send
    app_lib_data_to_send_t data_to_send;
    data_to_send.bytes = (const uint8_t *) &id;
    data_to_send.num_bytes = sizeof(id);
    data_to_send.dest_address = APP_ADDR_ANYSINK;
    data_to_send.src_endpoint = DATA_EP;
    data_to_send.dest_endpoint = DATA_EP;
    data_to_send.qos = APP_LIB_DATA_QOS_HIGH;
    data_to_send.flags = APP_LIB_DATA_SEND_FLAG_NONE;
    data_to_send.tracking_id = APP_LIB_DATA_NO_TRACKING_ID;

    // Send the data packet
    Shared_Data_sendData(&data_to_send, NULL);

    // Increment value to send
    id++;

    // Inform the stack that this function should be called again in
    // period_ms microseconds. By returning APP_SCHEDULER_STOP_TASK,
    // the stack won't call this function again.
    return period_ms;
}

/**
 * \brief   Data reception callback
 * \param   data
 *          Received data, \ref app_lib_data_received_t
 * \return  Result code, \ref app_lib_data_receive_res_e
 */
static app_lib_data_receive_res_e dataReceivedCb(
    const shared_data_item_t * item,
    const app_lib_data_received_t * data)
{
    (void) item;

    LOG(LVL_INFO, "dataReceivedCb");
    if ((data->num_bytes < 1) || (data->num_bytes!= sizeof(payload_periodic_t)))
    {
        // Data was not for this application
        LOG(LVL_INFO, "dataReceiveCb - data was not for this application");
        return APP_LIB_DATA_RECEIVE_RES_NOT_FOR_APP;
    }

    LOG(LVL_INFO, "dataReceivedCb");
    payload_periodic_t payload = *((payload_periodic_t *)data->bytes);

    /* Change the period for a new one */
    period_ms = payload.period_ms;

    // Data handled successfully
    return APP_LIB_DATA_RECEIVE_RES_HANDLED;
}

/*Unicast messages filter*/
static shared_data_item_t alltype_packets_filter =
{
    .cb = dataReceivedCb,
    .filter = {
        .mode = SHARED_DATA_NET_MODE_ALL,
        /* Filtering by source endpoint. */
        .src_endpoint = SET_PERIOD_EP,
        /* Filtering by destination endpoint. */
        .dest_endpoint = SET_PERIOD_EP,
        .multicast_cb = NULL
    }
};


/**
 * \brief   Initialization callback for application
 *
 * This function is called after hardware has been initialized but the
 * stack is not yet running.
 *
 */
void App_init(const app_global_functions_t * functions)
{
    (void) functions;

    LOG_INIT();
    LOG(LVL_INFO, "App_init");
    // Basic configuration of the node with a unique node address
    if (configureNodeFromBuildParameters() != APP_RES_OK)
    {
        // Could not configure the node
        // It should not happen except if one of the config value is invalid
        return;
    }

    // Set a periodic callback to be called after DEFAULT_PERIOD_MS
    period_ms = DEFAULT_PERIOD_MS;
    App_Scheduler_addTask_execTime(send_data_task,
                                   APP_SCHEDULER_SCHEDULE_ASAP,
                                   EXECUTION_TIME_US);

    // Set callback for received unicast messages
    Shared_Data_addDataReceivedCb(&alltype_packets_filter);

    // Start the stack
    lib_state->startStack();
}

