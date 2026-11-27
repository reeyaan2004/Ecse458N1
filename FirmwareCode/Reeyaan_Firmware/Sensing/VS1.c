/* Copyright 2020 Wirepas Ltd. All Rights Reserved.
 *
 * See file LICENSE.txt for full license details.
 *
 */

/*
 * @file    V4.c
 * @brief   Wirepas evaluation app sending an 80-byte payload every 3 seconds.
 *          The button is not required to trigger transmission.
 */

#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "shared_appconfig.h"
#include "api.h"
#include "node_configuration.h"
#include "led.h"
#include "shared_data.h"
#include "app_scheduler.h"
#include "board.h"
#include "i2c.h"
#include "bme68x.h"

#define DEBUG_LOG_MODULE_NAME "EVAL_APP"
/** To activate logs, configure the following line with "LVL_INFO". */
#define DEBUG_LOG_MAX_LEVEL LVL_INFO

#include "debug_log.h"


/** Convert message travel delay from 1/128th second to milliseconds. */
#define COARSE_TO_MS(delay)    (1000u * (delay) >> 7)

/** Application periodic message fixed data pattern byte length. */
#define PERIODIC_MSG_DATA_PATTERN_LEN   (8u)

/** Application periodic message sending period default value in seconds. */
#define DEFAULT_PERIOD_S    (3u)
/**
 * Application periodic message sending period default value in milliseconds.
 */
#define DEFAULT_PERIOD_MS   (DEFAULT_PERIOD_S*1000u)

/** The application will register for this type of app_config, corresponding to the measurement rate. */
#define CUSTOM_PERIOD_TYPE 0xC3

/** Time needed to execute the periodic work, in us. */
#define PERIODIC_WORK_EXECUTION_TIME_US (250u)

/** Keep the V3 packet format for compatibility with the MQTT receiver. */
#define BUTTON_PRESSED_STATE  (2u)
#define PAYLOAD_SIZE          (80u)
#define DEVICE_ID             (1u)

#define ENV_SAMPLE_PERIOD_MS 1000u
#define ENV_TASK_BUDGET_US   65000u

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
    /** Evaluation app "Periodic message" message ID. */
    MSG_ID_PERIODIC_MSG = 0,
    /** Evaluation app "Button pressed event" message ID. */
    MSG_ID_BUTTON_EVENT_MSG = 1,
    /** Evaluation app "Echo command response" message ID. */
    MSG_ID_ECHO_RESPONSE_MSG = 2,
    /** Evaluation app "LED get state response" message ID. */
    MSG_ID_LED_GET_STATE_RESPONSE_MSG = 3,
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

/** @brief Periodic message payload structure. */
typedef struct __attribute__((packed))
{
    /** Running counter value. */
    uint32_t counter_value;
    /** Easy to spot data pattern. */
    uint8_t data_pattern[PERIODIC_MSG_DATA_PATTERN_LEN];
} payload_periodic_t;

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

/** @brief Button event message payload structure. */
typedef struct __attribute__((packed))
{
    /** Id of pressed button. */
    uint8_t button_id;
    /** Button state value. */
    uint8_t button_state;
} payload_button_event_t;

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
        payload_periodic_t               periodic;
        payload_periodic_set_t           periodic_set_period;
        payload_button_event_t           button_event;
        payload_response_echo_t          resp_echo;
        payload_led_state_set_t          led_state_set;
        payload_led_state_get_t          led_state_get;
        payload_response_led_state_get_t resp_led_state_get;
    } payload;
} msg_t;

/** Interval between automatically transmitted 80-byte packets, in ms. */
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

/**
 * @brief   Function sending uplink data.

 * @param   id
 *          ID of message to send, @ref message_id_e.
 * @param   payload
 *          Pointer to message payload data to send.
 *
 * @return  Result code, APP_LIB_DATA_SEND_RES_SUCCESS means that data was
 *          accepted for sending. See @ref app_res_e for other result codes.
 */
static app_lib_data_send_res_e send_uplink_msg(message_id_e id,
                                               uint8_t * payload)
{
    msg_t msg; /* Create uplink message structure. */
    size_t msg_byte_size = sizeof(msg.id); /* Message to send byte size. */

    msg.id = (uint8_t)id;

    switch (msg.id)
    {
        case MSG_ID_PERIODIC_MSG:
            memcpy(&msg.payload.periodic,
                   (payload_periodic_t *)payload,
                   sizeof(payload_periodic_t));

            msg_byte_size += sizeof(payload_periodic_t);
            break;

        case MSG_ID_BUTTON_EVENT_MSG:
            memcpy(&msg.payload.button_event,
                   (payload_button_event_t *)payload,
                   sizeof(payload_button_event_t));

            msg_byte_size += sizeof(payload_button_event_t);
            break;
        case MSG_ID_ECHO_RESPONSE_MSG:
            memcpy(&msg.payload.resp_echo,
                   (payload_response_echo_t *)payload,
                   sizeof(payload_response_echo_t));

            msg_byte_size += sizeof(payload_response_echo_t);
            break;
        case MSG_ID_LED_GET_STATE_RESPONSE_MSG:
            memcpy(&msg.payload.resp_led_state_get,
                   (payload_response_led_state_get_t *)payload,
                   sizeof(payload_response_led_state_get_t));

            msg_byte_size += sizeof(payload_response_led_state_get_t);
            break;
        default:
            /* Invalid message ID given : send only invalid msg ID. */
            break;
    }

    /* Create a data packet to send. */
    app_lib_data_to_send_t data_to_send;
    data_to_send.bytes = (const uint8_t *) &msg;
    data_to_send.num_bytes = msg_byte_size;
    data_to_send.dest_address = APP_ADDR_ANYSINK;
    data_to_send.src_endpoint = DATA_EP;
    data_to_send.dest_endpoint = DATA_EP;
    data_to_send.qos = APP_LIB_DATA_QOS_HIGH;
    data_to_send.flags = APP_LIB_DATA_SEND_FLAG_NONE;
    data_to_send.tracking_id = APP_LIB_DATA_NO_TRACKING_ID;

    /* Send the data packet. */
    return Shared_Data_sendData(&data_to_send, NULL);
}

/**
    * @brief   Put a 32-bit value into a buffer in little-endian order.
    * @param   out
    *          Pointer to the output buffer (must be at least 4 bytes long).
    * @param   value
    *          The 32-bit value to write.
*/ 
//This function is used to ensure that the 32-bit value is stored in little-endian format, which is important for consistent data representation across different platforms.
//In other words, this is done so that the gateway can decode it consistantly 
static void put_u32_le(uint8_t *out, uint32_t value)
{
    out[0] = (uint8_t)value;
    out[1] = (uint8_t)(value >> 8);
    out[2] = (uint8_t)(value >> 16);
    out[3] = (uint8_t)(value >> 24);
}


static struct
{
    int32_t temperature_x100;
    uint32_t humidity_x100;
    uint32_t pressure_pa;
    bool valid;
} m_sensor_sample;


static struct bme68x_dev m_bme688;
static struct bme68x_conf m_bme688_conf;
static bool m_bme688_initialized;
static bool m_bme688_conversion_pending;

static BME68X_INTF_RET_TYPE bme688_transfer(i2c_xfer_t *transfer)
{
    i2c_res_e result = I2C_transfer(transfer, NULL);

    if (result != I2C_RES_OK)
    {
        LOG(LVL_ERROR, "BME688 I2C error: %d", (int)result);
        return -1;
    }

    return BME68X_INTF_RET_SUCCESS;
}

static BME68X_INTF_RET_TYPE bme688_read(
    uint8_t reg, uint8_t *data, uint32_t length, void *context)
{
    (void)context;

    if (length == 0u || length > UINT8_MAX)
    {
        return -1;
    }

    i2c_xfer_t transfer = {
        .address = BME688_I2C_ADDRESS,
        .write_ptr = &reg,
        .write_size = 1u,
        .read_ptr = data,
        .read_size = (uint8_t)length,
    };

    return bme688_transfer(&transfer);
}

static BME68X_INTF_RET_TYPE bme688_write(
    uint8_t reg, const uint8_t *data, uint32_t length, void *context)
{
    (void)context;
    uint8_t bytes[1u + BME68X_LEN_INTERLEAVE_BUFF];

    if (length == 0u || length > sizeof(bytes) - 1u)
    {
        return -1;
    }

    bytes[0] = reg;
    memcpy(&bytes[1], data, length);

    i2c_xfer_t transfer = {
        .address = BME688_I2C_ADDRESS,
        .write_ptr = bytes,
        .write_size = (uint8_t)(length + 1u),
    };

    return bme688_transfer(&transfer);
}

static void bme688_delay_us(uint32_t period_us, void *context)
{
    (void)context;

    app_lib_time_timestamp_hp_t end =
        lib_time->addUsToHpTimestamp(lib_time->getTimestampHp(), period_us);

    while (lib_time->isHpTimestampBefore(lib_time->getTimestampHp(), end))
    {
        /* Bosch uses this callback for reset and internal polling delays. */
    }
}

static int8_t init_bme688(void)
{
    m_bme688.intf = BME68X_I2C_INTF;
    m_bme688.read = bme688_read;
    m_bme688.write = bme688_write;
    m_bme688.delay_us = bme688_delay_us;

    int8_t result = bme68x_init(&m_bme688);
    if (result != BME68X_OK)
    {
        return result;
    }

    m_bme688_conf.os_temp = BME68X_OS_2X;
    m_bme688_conf.os_hum = BME68X_OS_2X;
    m_bme688_conf.os_pres = BME68X_OS_2X;
    m_bme688_conf.filter = BME68X_FILTER_OFF;
    m_bme688_conf.odr = BME68X_ODR_NONE;

    result = bme68x_set_conf(&m_bme688_conf, &m_bme688);
    if (result != BME68X_OK)
    {
        return result;
    }

    struct bme68x_heatr_conf heater = { .enable = BME68X_DISABLE };
    return bme68x_set_heatr_conf(BME68X_FORCED_MODE, &heater, &m_bme688);
}


static uint32_t task_sample_sensors(void)
{
    i2c_conf_t bus = {
        .clock = 100000u,
        .pullup = BOARD_I2C_PIN_PULLUP,
    };

    i2c_res_e bus_result = I2C_init(&bus);
    if (bus_result != I2C_RES_OK &&
        bus_result != I2C_RES_ALREADY_INITIALIZED)
    {
        m_sensor_sample.valid = false;
        m_bme688_conversion_pending = false;
        LOG(LVL_ERROR, "Sensor I2C init failed: %d", (int)bus_result);
        return ENV_SAMPLE_PERIOD_MS;
    }

    if (!m_bme688_initialized)
    {
        int8_t result = init_bme688();
        if (result != BME68X_OK)
        {
            m_sensor_sample.valid = false;
            LOG(LVL_ERROR, "BME688 init failed: %d", (int)result);
            return ENV_SAMPLE_PERIOD_MS;
        }

        m_bme688_initialized = true;
    }

    if (!m_bme688_conversion_pending)
    {
        int8_t result = bme68x_set_op_mode(BME68X_FORCED_MODE, &m_bme688);
        if (result != BME68X_OK)
        {
            m_sensor_sample.valid = false;
            m_bme688_initialized = false;
            LOG(LVL_ERROR, "BME688 start failed: %d", (int)result);
            return ENV_SAMPLE_PERIOD_MS;
        }

        m_bme688_conversion_pending = true;

        uint32_t duration_us = bme68x_get_meas_dur(
            BME68X_FORCED_MODE, &m_bme688_conf, &m_bme688);

        return (duration_us + 999u) / 1000u + 2u;
    }

    struct bme68x_data reading;
    uint8_t sample_count = 0u;
    int8_t result = bme68x_get_data(
        BME68X_FORCED_MODE, &reading, &sample_count, &m_bme688);

    m_bme688_conversion_pending = false;

    if (result != BME68X_OK || sample_count == 0u)
    {
        m_sensor_sample.valid = false;
        LOG(LVL_ERROR, "BME688 read failed: %d, samples=%u",
            (int)result, (unsigned)sample_count);
        return ENV_SAMPLE_PERIOD_MS;
    }

    m_sensor_sample.temperature_x100 = reading.temperature;
    m_sensor_sample.humidity_x100 = (reading.humidity + 5u) / 10u;
    m_sensor_sample.pressure_pa = reading.pressure;
    m_sensor_sample.valid = true;

    return ENV_SAMPLE_PERIOD_MS;
}


/**
 * @brief   Build the same 80-byte packet as V3.
 *
 * Byte 0: message ID (1)
 * Byte 1: 0 (no physical button press; automatic transmission)
 * Byte 2: state (2), kept for compatibility with V3
 * Byte 3: device ID
 * Bytes 4-79: 0
 */
static void THINGYTEST(uint8_t payload[PAYLOAD_SIZE])
{
    memset(payload, 0, PAYLOAD_SIZE);

    payload[0] = (uint8_t)MSG_ID_BUTTON_EVENT_MSG;
    payload[1] = 0u;
    payload[2] = (uint8_t)BUTTON_PRESSED_STATE;
    payload[3] = (uint8_t)DEVICE_ID;
    if (m_sensor_sample.valid)
    {
        payload[4] = 1u;
        put_u32_le(&payload[5], (uint32_t)m_sensor_sample.temperature_x100);
        put_u32_le(&payload[9], m_sensor_sample.humidity_x100);
        put_u32_le(&payload[13], m_sensor_sample.pressure_pa);
    }
}

/**
 * @brief   Send one 80-byte uplink automatically every m_period_ms (3000 ms
 *          by default). No button callback and no old 13-byte periodic data.
 * @return  Milliseconds until the scheduler runs this task again.
 */
static uint32_t task_send_periodic_msg(void)
{
    uint8_t payload[PAYLOAD_SIZE];
    THINGYTEST(payload);

    /* Preserve V3's destination, endpoints, QoS and packet length. */
    app_lib_data_to_send_t data_to_send;
    data_to_send.bytes = payload;
    data_to_send.num_bytes = sizeof(payload);
    data_to_send.dest_address = APP_ADDR_ANYSINK;
    data_to_send.src_endpoint = DATA_EP;
    data_to_send.dest_endpoint = DATA_EP;
    data_to_send.qos = APP_LIB_DATA_QOS_HIGH;
    data_to_send.flags = APP_LIB_DATA_SEND_FLAG_NONE;
    data_to_send.tracking_id = APP_LIB_DATA_NO_TRACKING_ID;

    app_lib_data_send_res_e result = Shared_Data_sendData(&data_to_send, NULL);

    if (result != APP_LIB_DATA_SEND_RES_SUCCESS)
    {
        LOG(LVL_ERROR, "Periodic uplink rejected: %d", (int)result);
    }

    /* Reschedule, rather than stopping after a single transmission. */
    return m_period_ms;
}

/**
 * @brief   Echo command response sending function
 * @param   delay
 *          Sink to node message delay
 */
static void send_echo_response_msg(uint32_t delay)
{
    /* Message payload data. */
    payload_response_echo_t payload =
    {
        .travel_time_ms = 0
    };

    /* Prevent overflow. In case of error "travel_time_ms" value is nil. */
    if (delay <= UINT32_MAX/1000u)
    {
        /*
         * Downlink propagation time is expressed in 1/128th second.
         * Have to convert it into millisecond.
         */
        payload.travel_time_ms = COARSE_TO_MS(delay);
    }

    /* Send message. */
    if (send_uplink_msg(MSG_ID_ECHO_RESPONSE_MSG,
                        (uint8_t *)&payload) != APP_LIB_DATA_SEND_RES_SUCCESS)
    {
        /*
         * Message was not accepted for sending.
         * Error handling can be performed here.
         */
    }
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
                                       PERIODIC_WORK_EXECUTION_TIME_US);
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
    payload_response_led_state_get_t payload; /* Message payload data. */

    /*
     * Check if requested LED is available on the board
     * and that led state table is big enough to hold all led's status.
     */
    uint8_t leds_num = Led_getNumber();

    if ((led_id < MAX_LED_PER_BOARD) && (led_id < leds_num) && (leds_num > 0))
    {
        /* Prepare payload data. */
        payload.led_id = led_id;
        payload.led_state = (uint8_t)m_table_led_state[led_id];

        /* Send message. */
        if (send_uplink_msg(MSG_ID_LED_GET_STATE_RESPONSE_MSG,
                            (uint8_t *)&payload) != APP_LIB_DATA_SEND_RES_SUCCESS)
        {
            /*
             * Message was not accepted for sending.
             * Error handling can be performed here.
             */
        }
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

    msg_t msg = {0};
    size_t received_size = data->num_bytes;

    if (received_size < sizeof(msg.id) || received_size > sizeof(msg))
    {
        return APP_LIB_DATA_RECEIVE_RES_NOT_FOR_APP;
    }

    memcpy(&msg, data->bytes, received_size);
    size_t msg_size = received_size - sizeof(msg.id);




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

    /* Validate the interval before converting seconds to milliseconds. */
    uint32_t interval_s = config->interval;

    if (interval_s < PERIODIC_MSG_PERIOD_SET_MIN_VAL_MS / 1000u ||
        interval_s > PERIODIC_MSG_PERIOD_SET_MAX_VAL_MS / 1000u)
    {
        LOG(LVL_ERROR, "Invalid reporting interval: %lu s",
            (unsigned long)interval_s);
        return;
    }

    LOG(LVL_INFO, "New app configuration interval_s=%lu",
        (unsigned long)interval_s);

    /* Set new periodic data transfer interval. */
    set_periodic_msg_period(interval_s * 1000u);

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


    /* Basic configuration of the node with a unique node address. */
    if (configureNodeFromBuildParameters() != APP_RES_OK)
    {
        /*
         * Could not configure the node.
         * It should not happen except if one of the config value is invalid.
         */
        return;
    }

    /* Register the BME688 sensor sampling task. */
    app_scheduler_res_e sensor_task_result =
        App_Scheduler_addTask_execTime(
            task_sample_sensors,
            10u,
            ENV_TASK_BUDGET_US
        );

    if (sensor_task_result != APP_SCHEDULER_RES_OK)
    {
        LOG(LVL_ERROR, "Could not schedule BME688 task: %d",
            (int)sensor_task_result);
    }

    /* Keep the existing 80-byte periodic transmission task. */
    m_period_ms = DEFAULT_PERIOD_MS;


    app_scheduler_res_e send_task_result =
        App_Scheduler_addTask_execTime(
            task_send_periodic_msg,
            APP_SCHEDULER_SCHEDULE_ASAP,
            PERIODIC_WORK_EXECUTION_TIME_US
        );

    if (send_task_result != APP_SCHEDULER_RES_OK)
    {
        LOG(LVL_ERROR, "Could not schedule periodic sender: %d",
            (int)send_task_result);
    }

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
