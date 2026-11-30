/* Copyright 2020 Wirepas Ltd. All Rights Reserved.
 *
 * See file LICENSE.txt for full license details.
 *
 */

/*
 * @file    app.c
 * @brief   This file is a helloworld app enabling wirepas mesh network
 *          capabilities experiments
 *          (see README for additional information)
 */

#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "shared_appconfig.h"
#include "api.h"
#include "node_configuration.h"
#include "led.h"
#include "button.h"
#include "shared_data.h"
#include "app_scheduler.h"
#include "uart_print.h"
#include "board.h"
#include "i2c.h"
#include "bme68x.h"


#define DEBUG_LOG_MODULE_NAME "EVAL_APP"
/** To activate logs, configure the following line with "LVL_INFO". */
#define DEBUG_LOG_MAX_LEVEL LVL_INFO

#include "debug_log.h"


/** Convert message travel delay from 1/128th second to milliseconds. */
#define COARSE_TO_MS(delay)    (1000u * (delay) >> 7)

/** Application periodic message sending period default value in seconds. */
#define DEFAULT_PERIOD_S    (10u)
/**
 * Application periodic message sending period default value in milliseconds.
 */
#define DEFAULT_PERIOD_MS   (DEFAULT_PERIOD_S*1000u)

/** The application will register for this type of app_config, corresponding to the measurement rate. */
#define CUSTOM_PERIOD_TYPE 0xC3

/** Scheduler budget for collecting mesh state and queueing the report. */
#define REPORT_WORK_EXECUTION_TIME_US (1000u)

/** Room for a reassembled v1.2.1 packet, kept outside the task stack. */
#define RX_CAPACITY 1500u

/**
 *  In this example the periodic data transfer interval is changed according
 *  to received configuration data or via regular downlink message.
 *  Configuration data structure is application dependent, in this example it
 *  is structured as followed:
 *      A period and eventually a custom data, to be filled with what you need.
 * */
typedef struct  __attribute__((packed))
{
    uint32_t interval;    /** Measurment rate in seconds. */
    /* uint16_t custom_data; */
} app_config_t;


/**
 * Application "periodic message period setup message" minimal allowed
 * period value in milliseconds (2 seconds).
 */
#define PERIODIC_MSG_PERIOD_SET_MIN_VAL_MS      (2000ul)
/**
 * Application "periodic message period setup message" maximal allowed
 * period value in milliseconds (20 minutes).
 */
#define PERIODIC_MSG_PERIOD_SET_MAX_VAL_MS      (1200000ul)

/** Maximal supported number of LEDs by this app. */
#define MAX_LED_PER_BOARD       (4u)

/** Endpoint used to communicate. */
#define DATA_EP        (1u)

/** Filter to process shared_appconfig updates. */
static uint16_t m_filter_id;
/**
 * @brief Message ID.
 * (range splitted in two (0-127 => UPLINK packet /
 * 128-255 => DOWNLINK packet)).
 */
typedef enum
{
    /** Evaluation app "Echo command response" message ID. */
    MSG_ID_ECHO_RESPONSE_MSG = 2,
    /** Evaluation app "LED get state response" message ID. */
    MSG_ID_LED_GET_STATE_RESPONSE_MSG = 3,
    /** Uplink containing the custom mesh report. */
    MSG_ID_CUSTOM_PAYLOAD = 5,
    /** Evaluation app "Periodic message period set" message ID. */
    MSG_ID_PERIODIC_MSG_PERIOD_SET_MSG = 128,
    /** Evaluation app "LED set state" message ID. */
    MSG_ID_LED_SET_STATE_MSG = 129,
    /** Evaluation app "LED get state" message ID. */
    MSG_ID_LED_GET_STATE_MSG = 130,
    /** Evaluation app "Echo command" message ID. */
    MSG_ID_ECHO_COMMAND_MSG = 131,
} message_id_e;


/** @brief LED state. */
typedef enum
{
    /** LED is switched OFF. */
    LED_STATE_OFF   = 0,
    /** LED is switched ON. */
    LED_STATE_ON    = 1
} led_state_e;

/* Uplink 0x05 wire format. All multi-byte integers are little-endian on
 * the nRF91. Fixed-width packed fields keep SDK padding, enum widths and
 * pointers out of the protocol. Each presence flag identifies available data. */
enum
{
    REPORT_HAS_RX       = 0x01,
    REPORT_HAS_FRAGMENT = 0x02,
    REPORT_HAS_NEIGHBOR = 0x04,
    REPORT_HAS_ROUTE    = 0x08,
    REPORT_HAS_SENSOR = 0x20,
    REPORT_HAS_GAS = 0x40,
    REPORT_RX_TRUNCATED = 0x10, /* RX exceeded the local capture capacity. */
};

typedef struct __attribute__((packed))
{
    uint32_t num_bytes;
    uint32_t src_address;
    uint32_t dest_address;
    uint32_t mac_src_address;
    uint32_t delay;             /* 1/128 s */
    uint32_t delay_hp;          /* 1/1024 s */
    uint8_t qos;
    uint8_t src_endpoint;
    uint8_t dest_endpoint;
    uint8_t hops;
    int8_t tx_power;
    int8_t rssi;
    uint16_t packet_id;         /* Valid with REPORT_HAS_FRAGMENT. */
    uint16_t fragment_offset;
    uint8_t last_fragment;
} received_fields_t;

typedef struct __attribute__((packed))
{
    uint32_t address;
    uint16_t last_update;
    uint8_t link_reliability;
    int8_t norm_rssi;
    uint8_t cost;
    uint8_t channel;
    uint8_t type;
    int8_t tx_power;
    int8_t rx_power;
    uint8_t diradv_support;
} neighbor_fields_t;

typedef struct __attribute__((packed))
{
    uint8_t state;
    uint32_t sink;
    uint32_t next_hop;
    uint8_t channel;
    uint8_t cost;
} route_fields_t;

typedef struct __attribute__((packed)) {
    uint32_t timestamp_ms;
    uint32_t packet_number;
    int32_t temperature_mC;
    uint32_t pressure_Pa;
    uint32_t humidity_centi_percentage;
    uint32_t gas_resistance_ohm;
    int32_t battery_mV;
    int32_t battery_mA;
    int32_t battery_temperature_centi_celsius;
} telemetry_sensor_sample;

static telemetry_sensor_sample m_sensor;
static bool m_sensor_valid;
static bool m_gas_valid;

/* Bytes 0..7 identify the report and part. RX, neighbor and route fields
 * occupy bytes 8..42, 43..56 and 57..67. Sensor fields occupy bytes 68..103; saved RX bytes start at 104. */
typedef struct __attribute__((packed)) custom_payload
{
    uint8_t id;
    uint8_t flags;
    uint32_t report_id;         /* Increments once per trigger. */
    uint16_t rx_offset;         /* Offset of this part in the saved RX bytes. */
    received_fields_t rx;
    neighbor_fields_t neighbor;
    route_fields_t route;
    telemetry_sensor_sample sensor;
    uint8_t rx_bytes[RX_CAPACITY]; /* Only used bytes go on the wire. */
} custom_payload_t;

typedef char check_report_size[(offsetof(custom_payload_t, rx_bytes) == 104) ? 1 : -1];




/*
 * REMINDER: Make Bosch return integer values instead of floats.
 * for example, 26.86 celsius = 2686 when calling the function
 */
 //Bosch API library for the sensor


static uint8_t bme688_address = 0x76; //Found in board.h for the 20065 board. Used to get the address of the BME688 memory address. 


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
    uint8_t tx_buffer[32];  //Declare local scratch buffer on the stack to hold the 1 byte address and 31 bytes of data to write. 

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

/* ------------------------------------------------------------------------------------------------------------------------------------------------*/
/* ----------------------------------------------   Sensor Sampling Section   -----------------------------------------------------------------------*/
/* ------------------------------------------------------------------------------------------------------------------------------------------------*/
static uint32_t sensor_sampling_task(void) //defined myself
{
    telemetry_sensor_sample *sample = &m_sensor;
    static bool pending = false;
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


/////////////////////////////////////////////

    /* Safety regarding sample being valid                                                        */

    /* Open Wirepas I2C  and configure it                             */
    /*----------------------------------------------------------------*/
    i2c_conf_t i2c_config = {.clock = 100000u,/* 100 kHz */
        .pullup = BOARD_I2C_PIN_PULLUP/*Use whatever config the board decidesis correct for the I2C pins on it*/}; 
        //Configure the setting we want to use for I2C



    i2c_res_e i2c_result = I2C_init(&i2c_config); //THIS is what initializes the I2C module and returns a code. That code is stored in i2c_result and then check if it passed or now. found in i2c.h


    if ((i2c_result != I2C_RES_OK) &&//If initialization didn't succeed and wasn't initialized before hand, something must have happened. Exit early.
        (i2c_result != I2C_RES_ALREADY_INITIALIZED))
    {
        m_sensor_valid = false; pending = false; return 1000u;
    }

    if (pending) {
        pending = false;
        goto read_measurement;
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
            
            //TESTING PURPOSES
            UartPrint_printf("[BME] bme68x_init FAILED: %d\r\n",
                        (int)result);
            
            
            I2C_close();
            m_sensor_valid = false; pending = false; return 1000u; //so initialized remains "false"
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
            m_sensor_valid = false; pending = false; return 1000u;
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

            I2C_close();
            m_sensor_valid = false; pending = false; return 1000u;
        }

        initialized = true;
    }

    /* -------------------------------------------------------------- */
    /* Trigger ONE BME688 measurement                                 */
    /* -------------------------------------------------------------- */

    result = bme68x_set_op_mode(BME68X_FORCED_MODE, &bme); //Foorced mode forces the bme688 sensor to read everything WE call it rather than relying on it's own internal loop.

    if (result != BME68X_OK) { //If sensor failed to get a sample, abort

        I2C_close();
        m_sensor_valid = false; pending = false; return 1000u;
    }

    //Ask Bosch how long this particular measurement takes. Need to include the 100 ms gas-heater duration.

    measurement_delay_us = bme68x_get_meas_dur(BME68X_FORCED_MODE, &conf, &bme);

    if (heater.enable == BME68X_ENABLE)
        measurement_delay_us += (uint32_t)heater.heatr_dur * 1000u;
    I2C_close();
    pending = true;
    return (measurement_delay_us + 999u) / 1000u + 1u;

read_measurement:
    result = bme68x_get_data(BME68X_FORCED_MODE, &data, &number_of_fields, &bme);

    I2C_close();


    if (result != BME68X_OK)
    {
      m_sensor_valid = false; pending = false; return 1000u;
    }

    if (number_of_fields == 0)
    {

        m_sensor_valid = false; pending = false; return 1000u;
    }


    /* Build telemetry struct                                        */
    /* -------------------------------------------------------------- */

    memset(sample, 0, sizeof(*sample));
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


    m_gas_valid = heater.enable == BME68X_ENABLE &&
        (data.status & BME68X_GASM_VALID_MSK) &&
        (data.status & BME68X_HEAT_STAB_MSK);
    m_sensor_valid = true;
    return 1000u;

}



/* Own the callback data until the next matching endpoint-1 reception. */
static struct
{
    received_fields_t rx;
    uint8_t flags;
    uint8_t bytes[RX_CAPACITY];
} m_last_rx;

/** @brief Periodic message set period payload data structure. */
typedef struct __attribute__((packed))
{
    /**
     * New periodic message period in milliseconds.
     * Note: Millisecond granulatity can be used when Low-latency operating
     * mode is enabled. When in Low-energy mode a millisecond granulatity
     * does not make sense as message travel time is long.
     */
    uint32_t new_period_ms;
} payload_periodic_set_t;

/** @brief Echo command response payload struture. */
typedef struct __attribute__((packed))
{
    /** Sink to node "echo command" travel time in milliseconds. */
    uint32_t travel_time_ms;
} payload_response_echo_t;

/** @brief LED set state payload structure. */
typedef struct __attribute__((packed))
{
    /** LED ID to change state. */
    uint8_t led_id;
    /** LED state to apply according to @ref led_state_e. */
    uint8_t led_state;
} payload_led_state_set_t;

/** @brief LED get state payload structure. */
typedef struct __attribute__((packed))
{
    /** LED ID to get state from. */
    uint8_t led_id;
} payload_led_state_get_t;

/** @brief LED get state response payload structure. */
typedef struct __attribute__((packed))
{
    /** LED ID. */
    uint8_t led_id;
    /** LED state (see @ref led_state_e). */
    uint8_t led_state;
} payload_response_led_state_get_t;

/** @brief Application message data structure. */
typedef struct __attribute__((packed))
{
    uint8_t id;
    union
    {
        payload_periodic_set_t           periodic_set_period;
        payload_response_echo_t          resp_echo;
        payload_led_state_set_t          led_state_set;
        payload_led_state_get_t          led_state_get;
        payload_response_led_state_get_t resp_led_state_get;
    } payload;
} msg_t;

/** Period between automatic reports, in milliseconds. */
static uint32_t m_period_ms;

/** Table holding all board's LED state. */
static led_state_e m_table_led_state[MAX_LED_PER_BOARD] = {0};

/** Unicast & broadcast messages handling callback */
static app_lib_data_receive_res_e unicast_broadcast_data_received_cb(
        const shared_data_item_t * item,
        const app_lib_data_received_t * data);

/** Unicast messages filter */
static shared_data_item_t unicast_packets_filter =
{
    .cb = unicast_broadcast_data_received_cb,
    .filter = {
        .mode = SHARED_DATA_NET_MODE_UNICAST,
        /* Filtering by source endpoint. */
        .src_endpoint = DATA_EP,
        /* Filtering by destination endpoint. */
        .dest_endpoint = DATA_EP,
        .multicast_cb = NULL
    }
};

/** Broadcast messages filter */
static shared_data_item_t broadcast_packets_filter =
{
    .cb = unicast_broadcast_data_received_cb,
    .filter = {
        .mode = SHARED_DATA_NET_MODE_BROADCAST,
        /* Filtering by source endpoint. */
        .src_endpoint = DATA_EP,
        /* Filtering by destination endpoint. */
        .dest_endpoint = DATA_EP,
        .multicast_cb = NULL
    }
};

/** Queue exactly the supplied wire bytes on the evaluation app endpoints. */
static app_lib_data_send_res_e send_uplink_msg(const void * msg, size_t length)
{
    app_lib_data_to_send_t data_to_send =
    {
        .bytes = (const uint8_t *)msg,
        .num_bytes = length,
        .dest_address = APP_ADDR_ANYSINK,
        .src_endpoint = DATA_EP,
        .dest_endpoint = DATA_EP,
        .qos = APP_LIB_DATA_QOS_HIGH,
        .flags = APP_LIB_DATA_SEND_FLAG_NONE,
        .tracking_id = APP_LIB_DATA_NO_TRACKING_ID,
    };
    return Shared_Data_sendData(&data_to_send, NULL);
}

/** Copy both pointer targets while the stack still owns the RX descriptor. */
static void save_received_data(const app_lib_data_received_t * data)
{
    received_fields_t rx =
    {
        .num_bytes = data->num_bytes,
        .src_address = data->src_address,
        .dest_address = data->dest_address,
        .mac_src_address = data->mac_src_address,
        .delay = data->delay,
        .delay_hp = data->delay_hp,
        .qos = (uint8_t)data->qos,
        .src_endpoint = data->src_endpoint,
        .dest_endpoint = data->dest_endpoint,
        .hops = data->hops,
        .tx_power = data->tx_power,
        .rssi = data->rssi,
    };
    uint8_t flags = REPORT_HAS_RX;
    size_t length = data->num_bytes;

    if (data->fragment_info != NULL)
    {
        rx.packet_id = data->fragment_info->packet_id;
        rx.fragment_offset = data->fragment_info->fragment_offset;
        rx.last_fragment = data->fragment_info->last_fragment;
        flags |= REPORT_HAS_FRAGMENT;
    }
    if (length > sizeof(m_last_rx.bytes))
    {
        length = sizeof(m_last_rx.bytes);
        flags |= REPORT_RX_TRUNCATED;
    }

    lib_system->enterCriticalSection();
    m_last_rx.rx = rx;
    m_last_rx.flags = flags;
    if (length > 0)
    {
        memcpy(m_last_rx.bytes, data->bytes, length);
    }
    lib_system->exitCriticalSection();
}

/** Build one snapshot, then send it. Both scheduler tasks use this routine. */
static void send_custom_payload(void)
{
    static uint32_t next_report_id;
    static custom_payload_t payload; /* Both task callbacks are serialized. */
    const size_t header_size = offsetof(custom_payload_t, rx_bytes);
    size_t max_size = lib_data->getDataMaxNumBytes().max_data_size;
    app_lib_state_route_info_t route = {0};
    app_lib_state_nbor_info_t neighbor = {0};
    app_lib_state_nbor_list_t list = { .number_nbors = 1, .nbors = &neighbor };

    payload.id = MSG_ID_CUSTOM_PAYLOAD;
    payload.report_id = next_report_id++;
    payload.rx_offset = 0;
    lib_system->enterCriticalSection();
    payload.flags = m_last_rx.flags;
    payload.rx = m_last_rx.rx;
    size_t remaining = payload.rx.num_bytes;
    if (remaining > sizeof(payload.rx_bytes))
    {
        remaining = sizeof(payload.rx_bytes);
    }
    memcpy(payload.rx_bytes, m_last_rx.bytes, remaining);
    lib_system->exitCriticalSection();

    memset(&payload.sensor, 0, sizeof(payload.sensor));
    if (m_sensor_valid)
    {
        payload.sensor = m_sensor;
        payload.flags |= REPORT_HAS_SENSOR;
        if (m_gas_valid) payload.flags |= REPORT_HAS_GAS;
    }

    payload.neighbor = (neighbor_fields_t){0};
    if (lib_state->getNbors(&list) == APP_RES_OK && list.number_nbors > 0)
    {
        payload.flags |= REPORT_HAS_NEIGHBOR;
        payload.neighbor = (neighbor_fields_t)
        {
            .address = neighbor.address,
            .last_update = neighbor.last_update,
            .link_reliability = neighbor.link_reliability,
            .norm_rssi = neighbor.norm_rssi,
            .cost = neighbor.cost,
            .channel = neighbor.channel,
            .type = neighbor.type,
            .tx_power = neighbor.tx_power,
            .rx_power = neighbor.rx_power,
            .diradv_support = neighbor.diradv_support,
        };
    }

    payload.route = (route_fields_t){0};
    if (lib_state->getRouteInfo(&route) == APP_RES_OK)
    {
        payload.flags |= REPORT_HAS_ROUTE;
        payload.route = (route_fields_t)
        {
            .state = (uint8_t)route.state,
            .sink = route.sink,
            .next_hop = route.next_hop,
            .channel = route.channel,
            .cost = route.cost,
        };
    }

    if (max_size < header_size || (max_size == header_size && remaining > 0))
    {
        LOG(LVL_ERROR, "Custom report header exceeds available packet space");
        return;
    }

    /* Normally one uplink. A full-size downlink plus its metadata may need
     * more space than one uplink. Repeat the header with the same report_id
     * and advance rx_offset so the receiver can place out-of-order parts. */
    size_t part_capacity = max_size - header_size;
    do
    {
        size_t count = remaining < part_capacity ? remaining : part_capacity;
        app_lib_data_send_res_e res = send_uplink_msg(&payload, header_size + count);
        if (res != APP_LIB_DATA_SEND_RES_SUCCESS)
        {
            LOG(LVL_ERROR, "Custom report %u offset %u rejected (%u)",
                (unsigned)payload.report_id, (unsigned)payload.rx_offset, (unsigned)res);
            return;
        }
        remaining -= count;
        if (remaining > 0)
        {
            memmove(payload.rx_bytes, payload.rx_bytes + count, remaining);
            payload.rx_offset += count;
        }
    } while (remaining > 0);
}

static uint32_t task_send_periodic_msg(void)
{
    send_custom_payload();
    return m_period_ms;
}

static uint32_t task_send_button_pressed_msg(void)
{
    send_custom_payload();
    return APP_SCHEDULER_STOP_TASK;
}

static void button_pressed_handler(uint8_t button_id, button_event_e event)
{
    (void)button_id;
    (void)event;
    /* Defer state queries and transmission to the scheduler. */
    App_Scheduler_addTask_execTime(task_send_button_pressed_msg,
                                   APP_SCHEDULER_SCHEDULE_ASAP,
                                   REPORT_WORK_EXECUTION_TIME_US);
}

/**
 * @brief   Echo command response sending function
 * @param   delay
 *          Sink to node message delay
 */
static void send_echo_response_msg(uint32_t delay)
{
    msg_t msg = { .id = MSG_ID_ECHO_RESPONSE_MSG };

    if (delay <= UINT32_MAX/1000u)
    {
        msg.payload.resp_echo.travel_time_ms = COARSE_TO_MS(delay);
    }
    send_uplink_msg(&msg, sizeof(msg.id) + sizeof(msg.payload.resp_echo));
}

/**
 * @brief   Periodic message period setup function
 *
 * @param   new_period_ms
 *          Received period value to apply
 */
static void set_periodic_msg_period(uint32_t new_period_ms)
{
    /*
     * Check new period value is in a valid range
     * and update period accordingly.
     */
    if ((new_period_ms >= PERIODIC_MSG_PERIOD_SET_MIN_VAL_MS) &&
            (new_period_ms <= PERIODIC_MSG_PERIOD_SET_MAX_VAL_MS))
    {
        m_period_ms = new_period_ms;

        /* Reschedule task to apply new period value. */
        App_Scheduler_addTask_execTime(task_send_periodic_msg,
                                       APP_SCHEDULER_SCHEDULE_ASAP,
                                       REPORT_WORK_EXECUTION_TIME_US);
    }
    else
    {
        /* Invalid period value do not change anything. */
    }
}

/**
 * @brief   LED state control function
 * @param   led_id
 *          LED ID of led to change state
 * @param   led_state
 *          Requested LED state to apply.
 */
static void set_led_state(uint8_t led_id, uint8_t led_state)
{
    /* Check if requested LED is available on the board. */
    uint8_t leds_num = Led_getNumber();

    if ((led_id < MAX_LED_PER_BOARD) && (led_id < leds_num) && (leds_num > 0))
    {
        /*
         * Valid LED ID requested:
         * execute command if valid LED state received.
         */
        if (led_state == LED_STATE_OFF)
        {
            Led_set(led_id,false); /* Switch off LED. */
            m_table_led_state[led_id] = LED_STATE_OFF;
        }
        else if (led_state == LED_STATE_ON)
        {
            Led_set(led_id,true); /* Switch on LED. */
            m_table_led_state[led_id] = LED_STATE_ON;
        }
        else
        {
            /* Invalid LED state received : do nothing. */
        }
    }
}

/**
 * @brief   LED get state send response function
 * @param   led_id
 *          LED ID to get status from.
 */
static void send_led_state(uint8_t led_id)
{
    /*
     * Check if requested LED is available on the board
     * and that led state table is big enough to hold all led's status.
     */
    uint8_t leds_num = Led_getNumber();

    if ((led_id < MAX_LED_PER_BOARD) && (led_id < leds_num) && (leds_num > 0))
    {
        msg_t msg = { .id = MSG_ID_LED_GET_STATE_RESPONSE_MSG };
        msg.payload.resp_led_state_get.led_id = led_id;
        msg.payload.resp_led_state_get.led_state = (uint8_t)m_table_led_state[led_id];
        send_uplink_msg(&msg, sizeof(msg.id) + sizeof(msg.payload.resp_led_state_get));
    }
}

/**
 * @brief   Data reception callback
 * @param   data
 *          Received data, @ref app_lib_data_received_t
 * @return  Result code, @ref app_lib_data_receive_res_e
 */
static app_lib_data_receive_res_e unicast_broadcast_data_received_cb(
        const shared_data_item_t * item,
        const app_lib_data_received_t * data)
{
    (void) item;

    save_received_data(data);
    if (data->num_bytes == 0)
    {
        return APP_LIB_DATA_RECEIVE_RES_NOT_FOR_APP;
    }

    /* Only a complete command may operate the LED or change the period. */
    if (data->fragment_info != NULL &&
        (data->fragment_info->fragment_offset != 0 || !data->fragment_info->last_fragment))
    {
        return APP_LIB_DATA_RECEIVE_RES_HANDLED;
    }

    /* All supported commands fit msg_t. Copy only the bytes supplied. */
    msg_t msg = {0};
    if (data->num_bytes > sizeof(msg))
    {
        return APP_LIB_DATA_RECEIVE_RES_HANDLED;
    }
    memcpy(&msg, data->bytes, data->num_bytes);
    size_t msg_size = data->num_bytes - sizeof(msg.id);

    /* Process incoming message according to message ID. */
    switch (msg.id)
    {
        /*
         * First check received message length match expected one.
         * If not the case do not change anything else execute action.
         */
        case MSG_ID_ECHO_COMMAND_MSG:
            if (msg_size == 0)
            {
                send_echo_response_msg(data->delay);
            }
            break;

        case MSG_ID_PERIODIC_MSG_PERIOD_SET_MSG:
            if (msg_size == sizeof(payload_periodic_set_t))
            {
                set_periodic_msg_period(
                        msg.payload.periodic_set_period.new_period_ms);
            }
            break;

        case MSG_ID_LED_SET_STATE_MSG:
            if (msg_size == sizeof(payload_led_state_set_t))
            {
                set_led_state(msg.payload.led_state_set.led_id,
                              msg.payload.led_state_set.led_state);
            }
            break;

        case MSG_ID_LED_GET_STATE_MSG:
            if (msg_size == sizeof(payload_led_state_get_t))
            {
                send_led_state(msg.payload.led_state_get.led_id);
            }
            break;

        default:    /* Unknown message ID : do nothing. */
            break;

    }

    /* Data handled successfully. */
    return APP_LIB_DATA_RECEIVE_RES_HANDLED;
}


/**
 * @brief Period change callback
 * This function is called when an app config message concerning period change has been received
 */
static void appConfigPeriodReceivedCb(uint16_t type,
                                      uint8_t length,
                                      uint8_t * value_p)
{
    app_config_t * config;

    if (type != CUSTOM_PERIOD_TYPE)
    {
        /* It should never happen as we registered only this type with this cb. */
        LOG(LVL_ERROR, "Wrong app config type");
        return;
    }

    if (length != sizeof(app_config_t))
    {
        /* Wrong size. */
        LOG(LVL_ERROR, "Wrong app config size");
        return;
    }

    config = (app_config_t *) value_p;

    LOG(LVL_INFO,
        "New app configuration  interval_s=%d",
        config->interval);

    /* Set new periodic data transfer interval. */
    set_periodic_msg_period(config->interval*1000);

}



/**
 * @brief   Initialization callback for application
 *
 * This function is called after hardware has been initialized but the
 * stack is not yet running.
 *
 */
void App_init(const app_global_functions_t * functions)
{
    (void) functions;

    LOG_INIT();
    LOG(LVL_INFO, "Evaluation App example start");

    shared_app_config_filter_t app_config_period_filter;

    /* Prepare the app_config filter for measurement rate. */
    app_config_period_filter.type = CUSTOM_PERIOD_TYPE;
    app_config_period_filter.cb = appConfigPeriodReceivedCb;
    Shared_Appconfig_addFilter(&app_config_period_filter, &m_filter_id);
    LOG(LVL_INFO, "Filter added for static period with id=%d\n", m_filter_id);


    uint8_t num_buttons;

    /* Basic configuration of the node with a unique node address. */
    if (configureNodeFromBuildParameters() != APP_RES_OK)
    {
        /*
         * Could not configure the node.
         * It should not happen except if one of the config value is invalid.
         */
        return;
    }

    num_buttons = Button_get_number();

    for (uint8_t button_id = 0; button_id < num_buttons; button_id++)
    {
        /* Register button pressed event on all user available button. */
        Button_register_for_event(button_id,
                                  BUTTON_PRESSED,
                                  button_pressed_handler);
    }

    /* Sensor conversion is split across scheduler invocations. The execution
     * budget is provisional: measure actual I2C/init duration on hardware. */
    App_Scheduler_addTask_execTime(sensor_sampling_task,
                                   APP_SCHEDULER_SCHEDULE_ASAP, 20000u);
    /* Send as soon as scheduled, then repeat at the configured period. */
    m_period_ms = DEFAULT_PERIOD_MS;
    App_Scheduler_addTask_execTime(task_send_periodic_msg,
                                   APP_SCHEDULER_SCHEDULE_ASAP,
                                   REPORT_WORK_EXECUTION_TIME_US);

    /* Set unicast & broadcast received messages callback. */
    Shared_Data_addDataReceivedCb(&unicast_packets_filter);
    Shared_Data_addDataReceivedCb(&broadcast_packets_filter);

    /*
     * Start the stack.
     * This is really important step, otherwise the stack will stay stopped and
     * will not be part of any network. So the device will not be reachable
     * without reflashing it.
     */
    lib_state->startStack();
}