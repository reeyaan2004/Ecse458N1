/* Copyright 2017 Wirepas Ltd. All Rights Reserved.
 *
 * See file LICENSE.txt for full license details.
 */

/*
 * \file    app.c
 * \brief   This file is a template for writing a custom application
 */

#include <stdlib.h>

//--------------------Wirepas included stuff-------------------------//
#include "api.h"
#include "node_configuration.h"
#include "shared_data.h"
#include "app_scheduler.h"
//-------------------------------------------------------------------//


//------------------------added #includes manually----------------------------------------------//
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
//-----------------------------------------------------------------------------------------------//


//-------------------------Wirepas included stuff----------------------//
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
//---------------------------------------------------------------------//

#define SENSOR_TASK_EXECUTION_TIME_US 200000u //added myself

/******************************************************************************************** */
/* ---------------------------------------------------------------------- */
/*                  CODE ADDED ON TOP OF WIREPAS' PROVIDED                */
/* ---------------------------------------------------------------------- */
/******************************************************************************************** */

//defines for the queue, consumer, producer
//#define TELEMETRY_QUEUE_SIZE 50
#define TELEMETRY_SAMPLE_INTERVAL_MS 2000u //2seconds     "u" means "unsigned int"
#define CONSUMER_INTERVAL_MS 100u //



/* Define the Data Structure */
typedef struct {

    uint8_t  version; //Useful for iteration purposes for different message payloads
    uint8_t  message_type;
    uint32_t packet_number; //userful to decode to know which packet was lost....Maybe add feature where you 
                                //would call from the central server to resend the packet.
                                //HIGHLY PROBABLY TO BE COMPLETELY UNNECESSARY AS WIREPAS MOST LIKELY HANDLES DROPPED PACKETS
                                //32 bit int large enough for 200+ years of operation for sampling every 2 seconds.
    uint32_t timestamp_ms;

    //BME680 sensor data
    int32_t temperature_mC;
    uint32_t pressure_Pa;
    uint32_t humidity_centi_percentage; //so 52.37% --> 5237. Meaning, no float for everything. Reconsstruct decimal after the fact
    uint32_t gas_resistance_ohm;

    //nPM1300 sensor data
    int32_t battery_mV;
    int32_t battery_mA;
    int32_t battery_temperature_centi_celsius;

} telemetry_sensor_sample;

//static uint8_t queue_total_count = 0;


/* ---------------------------------------------------------------------- */
/* Forward declarations                                                   */
/* ---------------------------------------------------------------------- */
//static bool wirepas_send(const telemetry_sensor_sample *sample); //////////////////////////////////////DOESN'T EXIST YET!!!!!!!!!!!!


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

#include <stdint.h> //standard C libraries
#include <stdbool.h>
#include <string.h>

#include "api.h" //Wirepas specific libraries
#include "board.h"
#include "i2c.h"

/*
 * REMINDER: Make Bosch return integer values instead of floats.
 * for example, 26.86 celsius = 2686 when calling the function
 */
#include "bme68x.h" //Bosch API library for the sensor


/* ---------------------------------------------------------------------- */
/*                  BME688 / Wirepas I2C interface                        */
/* ---------------------------------------------------------------------- */

static uint8_t bme688_address = BME688_I2C_ADDRESS; //Found in board.h for the 20065 board. Used to get the address of the BME688 memory address. 


/* Bosch calls this whenever it wants to read one or more BME688 registers.*/
//C stuff    return type          name 
static BME68X_INTF_RET_TYPE bme688_i2c_read(uint8_t reg_addr, uint8_t *reg_data, uint32_t length, void *intf_ptr) //Came from Bosch's common.h file. rewrote it because Bosch calls coines.h later.
{
    uint8_t address = *(uint8_t *)intf_ptr; //just reads intf_ptr's data and associates that to "address"
    /* Wirepas I2C HAL uses an 8-bit length field. bosch uses 32 bit for length*/
    if (length > 255u) {
        return BME68X_E_COM_FAIL;
    }

    i2c_xfer_t transfer = {// I2C tranfer for read and write transfer. Write is executed first, then Read. Behavior of I2C. came from i2c.h in /mcu/hal_api
        .address = address,

        /* First tell the BME688 which register we want. */
        .write_ptr = &reg_addr, //This passes the exact address you want to read
        .write_size = 1, //Read one byte. The amount of bytes one wants to read

        /* Then read the requested bytes. */
        .read_ptr = reg_data, //Tells the program WHERE TO write to. 
        .read_size = (uint8_t)length, //writes the data to that section. //We cast it back into int8 because Bosch gave us int32, but Wirepas only take int8. Bosch define it in bme68x_defs.h

        .custom = 0
    };

    i2c_res_e result = I2C_transfer(&transfer, NULL); //I2C_transfer returns code of operation. i2c_res_e contains all the possible return codes

    if (result == I2C_RES_OK) { //is passed. Great. If not, then fail. 
        return BME68X_INTF_RET_SUCCESS;
    }

    return BME68X_E_COM_FAIL;
}


/*
 * Bosch calls this whenever it wants to write BME688 registers.
 */
static BME68X_INTF_RET_TYPE bme688_i2c_write(uint8_t reg_addr, const uint8_t *reg_data, uint32_t length, void *intf_ptr)
{
    uint8_t address = *(uint8_t *)intf_ptr;

    /*
     * First byte = register address.
     * Following bytes = data to write.
     * I2C specific format
     *
     * Bosch's normal BME688 register writes are small, so 32 bytes is plenty for the moment
     */
    uint8_t tx_buffer[32];  //Declare local scratch buffer on the stack to hold the 1 byte address and 31 bytes of data t owrite. 

    if ((length + 1u) > sizeof(tx_buffer)) { //Check in cas bosch wants to write more than is possible with previously declared scratch size. Length is the length of the data to be written. lenght + 1 = data to write + 1 byte of addr
        return BME68X_E_COM_FAIL;
    }

    tx_buffer[0] = reg_addr;//write the register address that bosch wants to write to in the first byte position. 

    for (uint32_t i = 0; i < length; i++) { //Write the rest of the data into the scratch. Data is located in reg_data
        tx_buffer[i + 1u] = reg_data[i]; //tx_bugger now contains [reg_addr, reg_data[0]. reg_data[1], reg_data[2], reg_data[3]]
    }

    i2c_xfer_t transfer = { //Same as the read but with now the read fields set to null and 0. Because we're not rea
        .address = address,

        .write_ptr = tx_buffer,
        .write_size = (uint8_t)(length + 1u),

        .read_ptr = NULL,
        .read_size = 0,

        .custom = 0
    };

    i2c_res_e result = I2C_transfer(&transfer, NULL);

    if (result == I2C_RES_OK) {
        return BME68X_INTF_RET_SUCCESS;
    }

    return BME68X_E_COM_FAIL;
}


/*
Bosch needs a microsecond delay callback. It's in their bme68x_dev struct. Found in bme68x_defs.h
Wirepas itself documents this exact high precision timestamp code as a way to implement a short busy wait delay. from wms_time.h. Just took it from Wirepas
 */
static void bme688_delay_us(uint32_t period_us, void *intf_ptr)
{
    (void)intf_ptr;

    app_lib_time_timestamp_hp_t end_time;

    end_time = lib_time->addUsToHpTimestamp(lib_time->getTimestampHp(), period_us); //get_TimestampHp gets the time, then it adds period_us to lib_time and assignss that to end_time

    while (lib_time->isHpTimestampBefore(lib_time->getTimestampHp(), end_time)) //didn't need to #include wms_time because api.h already included wms_time.h and all the api folder .h files. 
    {
        /* Wait */ //Busy wait for however many microseconds bosh wants. I have no idea how much time that it. 5ms???? 5000us???????
    }
}


/*                     Actual sensor sampling code                           */
/* ------------------------------------------------------------------------- */

static bool sample_bme688(telemetry_sensor_sample *sample) //defined myself
{
    /* Keep the Bosch device/configuration structures between calls. We only initialize the sensor ONCE. To save power. */
    static struct bme68x_dev bme;
    static struct bme68x_conf conf;
    static struct bme68x_heatr_conf heater;

    static bool initialized = false; //initial condition of it not being activated
    static uint32_t packet_number = 0; //Initial condition of 0 samples at the start. 


    struct bme68x_data data;
    uint8_t number_of_fields = 0;
    uint32_t measurement_delay_us; //for bosch's requirement of needing a little time buffer
    int8_t result;


    /* Safety regarding sample being valid                                                        */

    if (sample == NULL) {//simply used to verify if the pointer has been passed correctly/is valid.
        return false;
    }

    /*Start with everything zero in the telemetry payload struct.
     * This means the nPM1300 fields will temporarily stay zero until we implement battery sampling later.
     */
    memset(sample, 0, sizeof(*sample)); //To scrub clean any residual data within the memory addresses used. 



    /* Open Wirepas I2C  and configure it                             */
    /*----------------------------------------------------------------*/
    i2c_conf_t i2c_config = {.clock = 100000u,/* 100 kHz */
        .pullup = BOARD_I2C_PIN_PULLUP/*Use whatever config the board decidesis correct for the I2C pins on it*/}; 
        //Configure the setting we want to use for I2C

    i2c_res_e i2c_result = I2C_init(&i2c_config); //THIS is what initializes the I2C module and returns a code. That code is stored in i2c_result and then check if it passed or now. found in i2c.h

    if ((i2c_result != I2C_RES_OK) &&//If initialization didn't succeed and wasn't initialized before hand, something must have happened. Exit early.
        (i2c_result != I2C_RES_ALREADY_INITIALIZED))
    {
        return false;
    }
    /*------------------------------------------------------------------*/


    /* Initialize BME688 once                                         */
    /* -------------------------------------------------------------- */

    if (!initialized) //Guarentees it runs the first time. Initializes the bme sensor the first time. Because the initialized variable is static, it survives after the function returns
    {
        
        //Tell bosch how to communicate with the Thingy:91X.
         
        bme.read = bme688_i2c_read; //These functions aren't CALLING the bme688_i2c_read functions because ther are no (). it assigns bme688_i2c's function address/or function itself to bme.read
        bme.write = bme688_i2c_write;
        bme.delay_us = bme688_delay_us;

        bme.intf = BME68X_I2C_INTF;
        bme.intf_ptr = &bme688_address;

        
        //Approximate ambient temperature used by Bosch for heater resistance calculation.
         
        bme.amb_temp = 25;


        /*
           This performs the BME688 soft reset, reads chip ID, and loads its factory calibration coefficients.
         */
        result = bme68x_init(&bme); //THIS INITIALIZES THE BME688 SENSOR. result stores the status code returned by Bosch. bme688x_init found in dme68x.h

        if (result != BME68X_OK) { //id it doesn't initializes, close the I2C and exit. in bme68x_defs.h, BME68X_OK is literally an INT8_C(0). So an int that's is 0. 
            I2C_close();
            return false; //so initialized remains "false"
        }


        /*
         * Sensor oversampling configuration.
         * We use oversampling to get a more accurate average value between multiple measurements. can be removed if deemed unnecessary
         * Same general configuration Bosch uses in its official forced-mode example. Used forced mode because it forces the sensor to sample now.
         */
        conf.filter = BME68X_FILTER_OFF; //some filtering function is turned off
        conf.odr = BME68X_ODR_NONE; //No periodeic output.

        conf.os_hum = BME68X_OS_16X; //takes 16 measurements 16X
        conf.os_pres = BME68X_OS_1X; //takes 1 measurements 1X
        conf.os_temp = BME68X_OS_2X; //takes 1 measurements 2X

        result = bme68x_set_conf(&conf, &bme);

        if (result != BME68X_OK) { //used to check if the previous conf operations succeeded. 
            I2C_close();
            return false;
        }
///////!!!!!!!!!!!!!!!!!!!We only need a few assigned and declared explicitely because when we first decalred them, C automatizally initialized every byte to 0 upon first initialization

        /*
         * Gas sensor heater configuration. Heat sensor to 300 C for 100 ms.
         * Useful for gas resistance, but !!!!!!!!!!!!!!!!!!!!!!!CAN BE COMMENTED OUT AS IT'S USEFULLNESS IS QUESTIONABLE. high power draw, localized heating ruining the temperatrue sensor.!!!!!!!!!!!!!!!!!1
         */
        heater.enable = BME68X_ENABLE;
        heater.heatr_temp = 300;
        heater.heatr_dur = 100;

        result = bme68x_set_heatr_conf(BME68X_FORCED_MODE,&heater, &bme);

        if (result != BME68X_OK) {
            I2C_close();
            return false;
        }

        initialized = true;
    }


    /* -------------------------------------------------------------- */
    /* Trigger ONE BME688 measurement                                 */
    /* -------------------------------------------------------------- */

    result = bme68x_set_op_mode(BME68X_FORCED_MODE, &bme); //Foorced mode forces the bme688 sensor to read everything WE call it rather than relying on it's own internal loop.

    if (result != BME68X_OK) { //If sensor failed to get a sample, abort
        I2C_close();
        return false;
    }


    //Ask Bosch how long this particular measurement takes. Need to include the 100 ms gas-heater duration.

    measurement_delay_us = bme68x_get_meas_dur(BME68X_FORCED_MODE, &conf, &bme);

    measurement_delay_us += ((uint32_t)heater.heatr_dur * 1000u); //measurement_delay is in microsecond
                                                                //so convert ms to us. 


    /*
     * Wait until the sensor has finished.
     */
    bme.delay_us(measurement_delay_us, bme.intf_ptr);


    /* Read compensated sensor results                                */
    /* -------------------------------------------------------------- */

    result = bme68x_get_data(BME68X_FORCED_MODE, &data, &number_of_fields, &bme);

    I2C_close();


    if ((result != BME68X_OK) || (number_of_fields == 0)) {
        return false;
    }


    /* Build telemetry struct                                        */
    /* -------------------------------------------------------------- */

    packet_number++;

    sample->version = 1;
    sample->message_type = 1; //I dont' really remember why I put this here but sure. Maybe delete it later. It's fine for now, but delete it later plz. 

    sample->packet_number = packet_number;


    /*
        Wirepas coarse timestamp: 128 ticks = 1 second

        Convert to milliseconds since boot.
     */
    sample->timestamp_ms = (uint32_t) (((uint64_t)lib_time->getTimestampCoarse() * 1000u) / 128u);


    /*
        Because BME68X_DO_NOT_USE_FPU is enabled: Bosch temperature = degrees C * 100
     
        Our struct wants milli-Celsius: //don't quite remember why I did this, but clearly, remove this and just do the bosch temperature value and then during the decode, divide by 100.
     
        E.g: for 23.45 C
        Bosch = 2345
        Ours  = 23450 mC
     */
    sample->temperature_mC = ((int32_t)data.temperature * 10);


    /*
        Bosch already gives pressure in Pascal.
     */
    sample->pressure_Pa = data.pressure; //////////don't forget to ask about this sample -> pressure_Pa thing!!!!!!!!!!


    /*
        Bosch integer humidity = %RH * 1000
        Our struct formatting = %RH * 100
     
        E.g: Bosch 52.370% -> 52370
            Ours 52.370%  -> 5237
     */
    sample->humidity_centi_percentage = data.humidity / 10u;


    /*
      Bosch already gives gas resistance in ohms.
     */
    sample->gas_resistance_ohm = data.gas_resistance;


    /*
        nPM1300 sampling no implemented yet, so these stay zero from memset().
     
        sample->battery_mV
        sample->battery_mA
        sample->battery_temperature_centi_celsius
     */


    return true;
}




#include "uart_print.h"

static void print_telemetry_sample_uart(const telemetry_sensor_sample *sample)
{
    if (sample == NULL)
    {
        UartPrint_printf("[UART] ERROR: sample pointer is NULL\r\n");
        return;
    }

    UartPrint_printf("\r\n========== TELEMETRY SAMPLE ==========\r\n");

    UartPrint_printf("Version:          %u\r\n",
                     (unsigned)sample->version);

    UartPrint_printf("Message type:     %u\r\n",
                     (unsigned)sample->message_type);

    UartPrint_printf("Packet number:    %lu\r\n",
                     (unsigned long)sample->packet_number);

    UartPrint_printf("Timestamp:        %lu ms\r\n",
                     (unsigned long)sample->timestamp_ms);

    UartPrint_printf("Temperature:      %ld mC\r\n",
                     (long)sample->temperature_mC);

    UartPrint_printf("Pressure:         %lu Pa\r\n",
                     (unsigned long)sample->pressure_Pa);

    UartPrint_printf("Humidity:         %lu.%02lu %%\r\n",
                     (unsigned long)(sample->humidity_centi_percentage / 100u),
                     (unsigned long)(sample->humidity_centi_percentage % 100u));

    UartPrint_printf("Gas resistance:   %lu ohm\r\n",
                     (unsigned long)sample->gas_resistance_ohm);

    UartPrint_printf("Battery voltage:  %ld mV\r\n",
                     (long)sample->battery_mV);

    UartPrint_printf("Battery current:  %ld mA\r\n",
                     (long)sample->battery_mA);

    UartPrint_printf("Battery temp:     %ld.%02ld C\r\n",
                     (long)(sample->battery_temperature_centi_celsius / 100),
                     (long)(sample->battery_temperature_centi_celsius % 100));

    UartPrint_printf("======================================\r\n");
}

/* ---------------------------------------------------------------------- */
/*              Simple produce/consume lockstep thingy                    */
/* ---------------------------------------------------------------------- */

/*
 * Simplified lockstep produce consumer, because context dictated that we don't care of past sensor readings.
 */
static telemetry_sensor_sample test_sample;
static bool test_sample_ready = false;


/* ---------------------------------------------------------------------- */
/* PRODUCER                                                               */
/* ---------------------------------------------------------------------- */

static bool telemetry_producer(void)
{
    /*
        Ask the BME688 sampling function to create one complete telemetry sample and place it into test_sample.
     */
    if (!sample_bme688(&test_sample))
    {
        UartPrint_printf("[PRODUCER] BME688 sampling failed\r\n");
        return false;
    }

    test_sample_ready = true; //Tell the consumer that there is now valid data available.

    return true;
}


/* ---------------------------------------------------------------------- */
/* CONSUMER                                                               */
/* ---------------------------------------------------------------------- */

static void telemetry_consumer(void)
{
    // Don't print anything unless the producer successfully created a sample.
    if (!test_sample_ready)
    {
        return;
    }

    /*
        For now, consume the sample by printing it.
        Later, this is where we would have the wirepas_send function implemented to send over the Mesh network. 
     */
    print_telemetry_sample_uart(&test_sample);


    test_sample_ready = false; //Now that the sample has been consumed, there is no more sample ready anymore. 
}

/* ---------------------------------------------------------------------- */
/* PERIODIC SENSOR TEST TASK                                              */
/* ---------------------------------------------------------------------- */

static uint32_t sensor_test_task(void)
{
    //Producer tries to obtain one new BME688 sample.
    //Only call the consumer if sampling succeeded.

    if (telemetry_producer())
    {
        telemetry_consumer();
    }

    //Tell the Wirepas application scheduler": call this function again in 2000 ms. 2s later"
    return TELEMETRY_SAMPLE_INTERVAL_MS;
}











































//----------------------------------------Wirepas included stuff--------------------------------------------------------//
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
/*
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
*/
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
    /*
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
    */

///------------------------------------------------------------------------------------------------------------------//
   (void) functions;

    LOG_INIT();
    LOG(LVL_INFO, "App_init");

    //Configure the Wirepas node.
    if (configureNodeFromBuildParameters() != APP_RES_OK)
    {
        return;
    }


    
      //Schedule the BME688 test task.
     
      //APP_SCHEDULER_SCHEDULE_ASAP means: run it once as soon as possible.
     
      //sensor_test_task() then returns 2000, which causes it to run again every 2 seconds.

    App_Scheduler_addTask_execTime(sensor_test_task, APP_SCHEDULER_SCHEDULE_ASAP, SENSOR_TASK_EXECUTION_TIME_US);

    Shared_Data_addDataReceivedCb(&alltype_packets_filter); //Adds metadata for send it over a mesh network??????


    //start wirepas
    lib_state->startStack();
}

