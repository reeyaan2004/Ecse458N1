/* Copyright 2017 Wirepas Ltd. All Rights Reserved.
 *
 * See file LICENSE.txt for full license details.
 */

/*
 * \file    app.c
 * \brief   This file is a template for writing a custom application
 */

#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>



#include "api.h"
#include "uart_print.h"
#include "node_configuration.h"

#define DEBUG_LOG_MODULE_NAME "TEST"
#define DEBUG_LOG_MAX_LEVEL LVL_INFO
#include "debug_log.h"

#define TEST_NETWORK_ADDRESS  0x123456
#define TEST_NETWORK_CHANNEL  1

/* ------------------------   Structure of the data to be sent   --------------------------------------------  */
typedef struct {

    uint32_t timestamp_ms; //maybe switch to uint64_t because 32bits is only 40 days ish. 
    uint32_t packet_number; //userful to decode to know which packet was lost....Maybe add feature where you 
                                //would call from the central server to resend the packet.
                                //HIGHLY PROBABLY TO BE COMPLETELY UNNECESSARY AS WIREPAS MOST LIKELY HANDLES DROPPED PACKETS
                                //32 bit int large enough for 200+ years of operation for sampling every 2 seconds.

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

//Forward declarations:
//static telemetry_sensor_sample test_sample;
//static bool test_sample_ready = false;



/* ------------------------------------------------------------------------------------------------------------------------------------------------*/
/* ---------------------------------------------------------  BME688x Bosch sensor API section  ---------------------------------------------------*/
/* ------------------------------------------------------------------------------------------------------------------------------------------------*/

#include "board.h"
#include "i2c.h"


/*
 * REMINDER: Make Bosch return integer values instead of floats.
 * for example, 26.86 celsius = 2686 when calling the function
 */
#include "bme68x.h" //Bosch API library for the sensor


static uint8_t bme688_address; //Found in board.h for the 20065 board. Used to get the address of the BME688 memory address. 


/* Bosch calls this whenever it wants to READ one or more BME688 registers.*/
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
    //TESTING PURPOSES
        UartPrint_printf(
    "[BME I2C READ] FAILED: reg=0x%02X len=%lu result=%d\r\n",
    (unsigned)reg_addr,
    (unsigned long)length,
    (int)result);
    

    return BME68X_E_COM_FAIL;
}

/*
 * Bosch calls this whenever it wants to WRITE BME688 registers.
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
    //TESTING PURPOSES
    UartPrint_printf(
    "[BME I2C READ] FAILED: reg=0x%02X len=%lu result=%d\r\n",
    (unsigned)reg_addr,
    (unsigned long)length,
    (int)result);


    return BME68X_E_COM_FAIL;
}

static void test_i2c_device(uint8_t address,
                            uint8_t reg,
                            const char *name)
{
    uint8_t value = 0;

    i2c_xfer_t transfer = {
        .address = address,
        .write_ptr = &reg,
        .write_size = 1,
        .read_ptr = &value,
        .read_size = 1,
        .custom = 0
    };

    i2c_res_e result = I2C_transfer(&transfer, NULL);
    
    //TESTING PURPOSES
    UartPrint_printf(
        "[I2C TEST] %s addr=0x%02X result=%d value=0x%02X\r\n",
        name,
        (unsigned)address,
        (int)result,
        (unsigned)value);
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

/* ------------------------------------------------------------------------------------------------------------------------------------------------*/
/* ----------------------------------------------   Sensor Sampling Section   -----------------------------------------------------------------------*/
/* ------------------------------------------------------------------------------------------------------------------------------------------------*/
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


    ///TESTING PURPOSES
    UartPrint_printf("[TEST 1] entry address = 0x%02X\r\n",
                 (unsigned)bme688_address);

    memset(sample, 0, sizeof(*sample));


    //TESTING PURPOSES
    UartPrint_printf("[TEST 2] after memset address = 0x%02X\r\n",
                 (unsigned)bme688_address);


/////////////////////////////////////////////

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






//TESTING PURPOSES
    UartPrint_printf("[TEST 3] before I2C_init address = 0x%02X\r\n",
                 (unsigned)bme688_address);




    i2c_res_e i2c_result = I2C_init(&i2c_config); //THIS is what initializes the I2C module and returns a code. That code is stored in i2c_result and then check if it passed or now. found in i2c.h

//TEST PURPOSES
    UartPrint_printf("[TEST 5] after I2C_init address = 0x%02X\r\n",
                 (unsigned)bme688_address);


    if ((i2c_result != I2C_RES_OK) &&//If initialization didn't succeed and wasn't initialized before hand, something must have happened. Exit early.
        (i2c_result != I2C_RES_ALREADY_INITIALIZED))
    {
        //TEST
        UartPrint_printf("[BME] I2C_init FAILED: %d\r\n",
                         (int)i2c_result);
        return false;
    }

    //TESTING PURPOSES
    UartPrint_printf("[BME] configured address = 0x%02X\r\n",
                 (unsigned)bme688_address);

    test_i2c_device(0x76, 0xD0, "BME688");
    test_i2c_device(0x77, 0xD0, "BME688 alt");
    test_i2c_device(0x1D, 0x00, "ADXL367");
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
        //TESTING PURPOSES
        UartPrint_printf("[BME] address = 0x%02X\r\n",
                 (unsigned)bme688_address);



        result = bme68x_init(&bme); //THIS INITIALIZES THE BME688 SENSOR. result stores the status code returned by Bosch. bme688x_init found in dme68x.h

        if (result != BME68X_OK) { //id it doesn't initializes, close the I2C and exit. in bme68x_defs.h, BME68X_OK is literally an INT8_C(0). So an int that's is 0. 
            
            //TESTING PURPOSES
            UartPrint_printf("[BME] bme68x_init FAILED: %d\r\n",
                        (int)result);
            
            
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

            //TESTING PURPOSES
            UartPrint_printf("[BME] bme68x_set_conf FAILED: %d\r\n",
                     (int)result);   


            I2C_close();
            return false;
        }
///////!!!!!!!!!!!!!!!!!!!We only need a few assigned and declared explicitely because when we first decalred them, C automatizally initialized every byte to 0 upon first initialization

        /*
         * Gas sensor heater configuration. Heat sensor to 300 C for 100 ms.
         * Useful for gas resistance, but !!!!!!!!!!!!!!!!!!!!!!!CAN BE COMMENTED OUT AS IT'S USEFULLNESS IS QUESTIONABLE. high power draw, localized heating ruining the temperatrue sensor.!!!!!!!!!!!!!!!!!1
         */
        heater.enable = BME68X_DISABLE; //BME68X_DISABLE/BME68X_ENABLE to disable/enable the heater
        heater.heatr_temp = 300;
        heater.heatr_dur = 100;

        result = bme68x_set_heatr_conf(BME68X_FORCED_MODE,&heater, &bme);

        if (result != BME68X_OK) {

            //TESTING PURPOSES
            UartPrint_printf("[BME] bme68x_set_heatr_conf FAILED: %d\r\n",
                     (int)result);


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

        //TESTING PURPOSES
        UartPrint_printf("[BME] bme68x_set_op_mode FAILED: %d\r\n",
                    (int)result);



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


    //if ((result != BME68X_OK) || (number_of_fields == 0)) {
    //    return false;
    //}


    if (result != BME68X_OK)
    {
        //TESTING PURPOSES
        UartPrint_printf("[BME] bme68x_get_data FAILED: %d\r\n",
                       (int)result);


      return false;
    }

    if (number_of_fields == 0)
    {
        //TESTING PURPOSES
        UartPrint_printf("[BME] get_data returned ZERO fields\r\n");


        return false;
    }


    /* Build telemetry struct                                        */
    /* -------------------------------------------------------------- */

    packet_number++;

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

static void print_telemetry_sample_uart(const telemetry_sensor_sample *sample)
{
    if (sample == NULL)
    {
        UartPrint_printf("[UART] ERROR: sample pointer is NULL\r\n");
        return;
    }

    UartPrint_printf("\r\n========== TELEMETRY SAMPLE ==========\r\n");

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

#if 0 //remove this later
/*-------------------------------------------------------------------------------------------------------------------*/
/* --------------------------------------   Callable Functions   --------------------------------------------------*/
/*-------------------------------------------------------------------------------------------------------------------*/

/*
 * Simplified lockstep produce consumer, because context dictated that we don't care of past sensor readings.
 */

/* --- Producer ---*/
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


/* --- Consumer ---*/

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
#endif


/*--------------------------------------------------------------------------------------------------------------------------------------------*/
/* --------------------------------------------------------   Helper Functions   -------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------------------------------------------*/
static void print_raw_telemetry_uart(const telemetry_sensor_sample *sample)
{
    if (sample == NULL)
    {
        UartPrint_printf("[RAW] ERROR: sample is NULL\r\n");
        return;
    }

    const uint8_t *bytes = (const uint8_t *)sample;

    UartPrint_printf("\r\nRAW BYTES (%u bytes):\r\n",
                     (unsigned)sizeof(*sample));

    for (uint32_t i = 0; i < sizeof(*sample); i++)
    {
        UartPrint_printf("%02X ", bytes[i]);
    }

    UartPrint_printf("\r\n");
}


/*--------------------------------------------------------------------------------------------------------------------------------------------*/
/* --------------------------------------------------------   App_init() block   -------------------------------------------------------------*/
/*--------------------------------------------------------------------------------------------------------------------------------------------*/


void App_init(const app_global_functions_t *functions)
{
    (void)functions;

    bme688_address = 0x76;

    LOG_INIT();
    UartPrint_printf("[BME] configured address = 0x%02X\r\n",
                 (unsigned)bme688_address);

    UartPrint_printf("\r\n");
    UartPrint_printf("====================================\r\n");
    UartPrint_printf("BME688 SENSOR TEST STARTING\r\n");
    UartPrint_printf("====================================\r\n");

    telemetry_sensor_sample sample;

    while (1)
    {
        UartPrint_printf("\r\nTaking BME688 sample...\r\n");

        if (sample_bme688(&sample))
        {
            UartPrint_printf("Sample successful\r\n");
            
            //Human readable format
            print_telemetry_sample_uart(&sample);

            //Hexadecimal format
            print_raw_telemetry_uart(&sample);
        }
        else
        {
            UartPrint_printf("ERROR: BME688 sampling failed\r\n");
        }

        /*
         * Wait 1 second before taking another sample.
         * bme688_delay_us() ignores its second argument,
         * so NULL is fine here.
         */
        bme688_delay_us(1000000u, NULL);
    }
}