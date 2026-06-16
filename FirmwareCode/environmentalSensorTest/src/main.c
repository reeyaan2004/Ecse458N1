#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <stdio.h>
#include <zephyr/sys/printk.h>

#define TELEMETRY_INTERVAL K_SECONDS(2)
#define QUEUE_MAX_MESSAGES 50  /* Buffer up to 50 offline samples (100 seconds worth under a current 2 seconds between samples) */
#define SENDER_THREAD_STACK 2048
#define SENDER_THREAD_PRIORITY 5

/*-----------------------------------------------------------------------------------------------*/
/*---------------------------------Enable DECT NR+/Wirepas API/Mesh network code------------------------------------------*/
/*-----------------------------------------------------------------------------------------------*/





/*-----------------------------------------------------------------------------------------------*/



/* Global device pointers */
static const struct device *charger;
static const struct device *bme680_dev;

/* Define the Data Structure */
struct telemetry_payload {
    int64_t timestamp_ms;
    struct sensor_value temp;
    struct sensor_value press;
    struct sensor_value humidity;
    struct sensor_value gas;
    struct sensor_value batt_voltage;
    struct sensor_value batt_current;
    struct sensor_value batt_temp;
};

/* Define the Message Queue */
/* This reserves RAM to hold 50 telemetry_payload structs safely */
K_MSGQ_DEFINE(telemetry_msgq, sizeof(struct telemetry_payload), QUEUE_MAX_MESSAGES, 4);

/* Forward declaration for the work item */
static void telemetry_sampler_handler(struct k_work *work);

/*Define the work item*/
K_WORK_DELAYABLE_DEFINE(telemetry_sampler, telemetry_sampler_handler);

/* ---------------------------------------------------------------------- */
/* CONSUMER: The Dedicated Networking Thread (Send telemetry payload)     */
/* ---------------------------------------------------------------------- */

void package_and_send_mqtt(struct telemetry_payload *data) {
    /* Create a text buffer large enough to hold the complete JSON string */
    char json_payload[256];

    /* Format the telemetry struct into a valid JSON string using snprintf */
    snprintf(json_payload, sizeof(json_payload),
             "{"
             "\"timestamp\":%lld,"
             "\"temperature_c\":%d.%06d,"
             "\"atm_presssure_kpa\":%d.%06d,"
             "\"humidity_percentage\":%d.%06d,"
             "\"gas_resistance_ohm\":%d.%06d,"
             "\"battery_voltage\":%d.%06d,"
             "\"battery_acurrent\":%d.%06d,"
             "\"battery_temperature\":%d.%06d"
             "}",
             data->timestamp_ms,
             data->temp.val1, data->temp.val2,
             data->press.val1, data->press.val2,
             data->humidity.val1, data->humidity.val2,
             data->gas.val1, data->gas.val2,
             data->batt_voltage.val1, data->batt_voltage.val2,
             data->batt_current.val1, data->batt_current.val2,
             data->batt_temp.val1, data->batt_temp.val2);

    /* * Print the exact JSON string to the UART console.
     * This is what will show up when you run `sudo screen /dev/ttyACM0`
     */
    printk("\n[NETWORK] Formatted MQTT JSON Payload:\n%s\n\n", json_payload);
    
    /* * Eventually, Wirepas code goes here to send the data over Wirepas mesh network via Wirepas API:

     */

    //k_sleep(K_MSEC(500)); /* Simulating the network delay */
}



/* PURELY FOR TESTING OF NETWORK OUTAGE AND DATA QUEUEING ARCHITECTURE*/
// void package_and_send_mqtt(struct telemetry_payload *data) {
//     // ... [your snprintf and printk code] ...
//         char json_payload[256];

//     /* Format the telemetry struct into a valid JSON string using snprintf */
//     snprintf(json_payload, sizeof(json_payload),
//              "{"
//              "\"timestamp\":%lld,"
//              "\"temperature_c\":%d.%06d,"
//              "\"atm_presssure_kpa\":%d.%06d,"
//              "\"humidity_percentage\":%d.%06d,"
//              "\"gas_resistance_ohm\":%d.%06d,"
//              "\"battery_voltage\":%d.%06d,"
//              "\"battery_acurrent\":%d.%06d,"
//              "\"battery_temperature\":%d.%06d"
//              "}",
//              data->timestamp_ms,
//              data->temp.val1, data->temp.val2,
//              data->press.val1, data->press.val2,
//              data->humidity.val1, data->humidity.val2,
//              data->gas.val1, data->gas.val2,
//              data->batt_voltage.val1, data->batt_voltage.val2,
//              data->batt_current.val1, data->batt_current.val2,
//              data->batt_temp.val1, data->batt_temp.val2);

//     /* * Print the exact JSON string to the UART console.
//      * This is what will show up when you run `sudo screen /dev/ttyACM0 15200`
//      */
//     printk("\n[NETWORK] Formatted MQTT JSON Payload:\n%s\n\n", json_payload);


//     printk("[NETWORK] Simulating massive network delay... blocking for 15 seconds.\n");
    
//     /* The sampler runs every 2 seconds. 
//      * If the sender pauses for 15 seconds, a backlog of 7-8 messages will pile up in the queue during every send cycle
//      */
//     k_sleep(K_SECONDS(15)); 
// }


void mqtt_sender_thread(void)
{
    struct telemetry_payload incoming_data;

    printk("[NETWORK] Sender thread started. Waiting for data...\n");

    while (1) {
        /* * k_msgq_get will block this thread FOREVER until data enters the queue.
         * It consumes zero CPU cycles while waiting.
         */
        k_msgq_get(&telemetry_msgq, &incoming_data, K_FOREVER);

        /* We have a packet, call function and attempt to send it. */
        package_and_send_mqtt(&incoming_data);
    }
}

/* Define and start the networking thread automatically */
K_THREAD_DEFINE(sender_tid, SENDER_THREAD_STACK,
                mqtt_sender_thread, NULL, NULL, NULL,
                SENDER_THREAD_PRIORITY, 0, 0);

/* ---------------------------------------------------------------------- */
/* PRODUCER: The Strict Timer-Based Sampler (Creates telemetry)           */
/* ---------------------------------------------------------------------- */

static void telemetry_sampler_handler(struct k_work *work)
{
    struct telemetry_payload new_sample;

    /* Get Zephyr's hardware uptime in milliseconds as our timestamp */
    new_sample.timestamp_ms = k_uptime_get();

    /* Fetch BME680 Data */
    sensor_sample_fetch(bme680_dev);
    sensor_channel_get(bme680_dev, SENSOR_CHAN_AMBIENT_TEMP, &new_sample.temp);
    sensor_channel_get(bme680_dev, SENSOR_CHAN_PRESS, &new_sample.press);
    sensor_channel_get(bme680_dev, SENSOR_CHAN_HUMIDITY, &new_sample.humidity);
    sensor_channel_get(bme680_dev, SENSOR_CHAN_GAS_RES, &new_sample.gas);

    /* Fetch Battery Data */
    sensor_sample_fetch(charger);
    sensor_channel_get(charger, SENSOR_CHAN_GAUGE_VOLTAGE, &new_sample.batt_voltage);
    sensor_channel_get(charger, SENSOR_CHAN_GAUGE_AVG_CURRENT, &new_sample.batt_current);
    sensor_channel_get(charger, SENSOR_CHAN_GAUGE_TEMP, &new_sample.batt_temp);

    /* Push the populated struct into the Message Queue */
    int ret = k_msgq_put(&telemetry_msgq, &new_sample, K_NO_WAIT);
    
    if (ret == 0) {
        printk("[SAMPLER] Sample queued successfully. (Used %d/%d queue slots)\n", 
               k_msgq_num_used_get(&telemetry_msgq), QUEUE_MAX_MESSAGES);
    } else {
        /* This happens if the network is down for so long that the 50-message queue fills up */
        printk("[SAMPLER] WARNING: Message queue full! Dropping sample.\n");
    }

    /* Reschedule strictly for 2 seconds from now */
    k_work_reschedule(&telemetry_sampler, TELEMETRY_INTERVAL);
}

/* ---------------------------------------------------------------------- */
/* MAIN: Hardware wake up verification                                                     */
/* ---------------------------------------------------------------------- */

int main(void)
{
    /* Initialize Hardware */
    bme680_dev = DEVICE_DT_GET_ANY(bosch_bme680);
    if (!device_is_ready(bme680_dev)) {
        printk("Error: BME680 device not ready.\n");
        return 0;
    }

    charger = DEVICE_DT_GET(DT_NODELABEL(npm1300_charger));
    if (!device_is_ready(charger)) {
        printk("Error: nPM1300 charger not ready!\n");
        return 0;
    }

    printk("System initialized. Starting dual-thread telemetry...\n");

    /*Activate DECT NR+ or Wirepas, whatever the thing ends up being*/
    /*TO BE IMPLEMENTED*/

    /* Start off the sampler */
    k_work_reschedule(&telemetry_sampler, K_NO_WAIT);

    /* Sleep main thread forever */
    k_sleep(K_FOREVER);
    return 0;
}