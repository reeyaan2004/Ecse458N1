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


#define DEBUG_LOG_MODULE_NAME "EVAL_APP"
/** To activate logs, configure the following line with "LVL_INFO". */
#define DEBUG_LOG_MAX_LEVEL LVL_INFO

#include "debug_log.h"


/** Convert message travel delay from 1/128th second to milliseconds. */
#define COARSE_TO_MS(delay)    (1000u * (delay) >> 7)

/** Application periodic message fixed data pattern byte length. */
#define PERIODIC_MSG_DATA_PATTERN_LEN   (8u)

/** Application periodic message sending period default value in seconds. */
#define DEFAULT_PERIOD_S    (10u)
/**
 * Application periodic message sending period default value in milliseconds.
 */
#define DEFAULT_PERIOD_MS   (DEFAULT_PERIOD_S*1000u)

/** The application will register for this type of app_config, corresponding to the measurement rate. */
#define CUSTOM_PERIOD_TYPE 0xC3

/** Time needed to execute the periodic work, in us. */
#define PERIODIC_WORK_EXECUTION_TIME_US (250u)

/** Button pressed event ID. */
#define BUTTON_PRESSED_STATE  (2u)
/** Time needed to execute the send "button pressed message" task, in us. */
#define TASK_EXEC_TIME_US_SEND_BUTTON_PRESSED_MSG (250u)

// Device Id  so that we can differentiate between the different thingies sending the message 
#define DEVICE_ID 1u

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

/** Application periodic message fixed data pattern. */
static const uint8_t m_periodic_data_pattern[PERIODIC_MSG_DATA_PATTERN_LEN] =
                                            {0x0A,0x0B,0x0B,0x0A,0x0A,0x0C,0x0D,0x0C};

/** Button ID which was pressed */
static volatile uint8_t m_button_pressed_id;

/** Period to send PERIODIC message, in us. */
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
 * @brief   Task to send periodic message.
 *
 *          This task will be executed every m_period_ms milliseconds by
 *          the app_scheduler. You can do anything you want for
 *          PERIODIC_WORK_EXECUTION_TIME_US.
 *          In this example, a monotonically increasing 32-bit value followed
 *          by the data pattern "0x0A 0x0B 0x0B 0x0A 0x0A 0x0C 0x0D 0x0C"
 *          is sent to the sink.
 *
 * @return  next task execution time moment.
 */
static uint32_t task_send_periodic_msg(void)
{
    static uint32_t counter_value = 0;
    payload_periodic_t payload; /* Message payload data. */

    payload.counter_value = counter_value;
    memcpy(payload.data_pattern,
           m_periodic_data_pattern,
           sizeof(m_periodic_data_pattern));

    /* Send message. */
    if (send_uplink_msg(MSG_ID_PERIODIC_MSG,
                        (uint8_t *)&payload) != APP_LIB_DATA_SEND_RES_SUCCESS)
    {
        /*
         * Message was not accepted for sending.
         * Error handling can be performed here.
         */
    }

    /* Increment value to send. */
    counter_value++;

    /*
     * Inform the stack that this function should be called again in
     * m_period_ms milliseconds. By returning APP_SCHEDULER_STOP_TASK,
     * the scheduler will remove the task.
     */
    return m_period_ms;
}

/**
 * @brief   Task handling "button pressed" message sending
 *
 *          This task will be called each time a button pressed event
 *          is generated.
 *          Note: Some event might be missed if new interrupts are generated and
 *          some previous message sending process is not over.
 *          Only the last event is sent.
 *
 *          This task is called when a button is pressed down.
 */
static void THINGYTEST(uint8_t payload[80])
{
    memset(payload, 0, 80);

    payload[0] = (uint8_t)MSG_ID_BUTTON_EVENT_MSG;
    payload[1] = m_button_pressed_id;
    payload[2] = (uint8_t)BUTTON_PRESSED_STATE;
    payload[3] = (uint8_t)DEVICE_ID;
}

static uint32_t task_send_button_pressed_msg(void)
{
    uint8_t payload[80];

    THINGYTEST(payload);

    /* Send using the same Wirepas destination, endpoints and QoS. */
    app_lib_data_to_send_t data_to_send;
    data_to_send.bytes = payload;
    data_to_send.num_bytes = sizeof(payload);
    data_to_send.dest_address = APP_ADDR_ANYSINK;
    data_to_send.src_endpoint = DATA_EP;
    data_to_send.dest_endpoint = DATA_EP;
    data_to_send.qos = APP_LIB_DATA_QOS_HIGH;
    data_to_send.flags = APP_LIB_DATA_SEND_FLAG_NONE;
    data_to_send.tracking_id = APP_LIB_DATA_NO_TRACKING_ID;

    if (Shared_Data_sendData(&data_to_send, NULL) != APP_LIB_DATA_SEND_RES_SUCCESS)
    {
        /* Message was not accepted for sending. */
    }

    return APP_SCHEDULER_STOP_TASK;
}

/**
 * @brief   Callback for button pressed event which store information to send in
 *          the "button event message"
 *
 *          This function will be called each time a button pressed event
 *          is generated.
 *
 * @param   button_id
 *          Button's number that was pressed
 * @param   event
 *          Always BUTTON_PRESSED here
 *
 * This function is called when a button is pressed down.
 */
static void button_pressed_handler(uint8_t button_id, button_event_e event)
{
    (void) event;

    /* Store button_id to process it in a dedicated application task. */
    m_button_pressed_id = button_id;

    /*
     * Send "button pressed message" in a single shot application task (called
     * each time button is pressed) as we are here in an IRQ context.
     */
    App_Scheduler_addTask_execTime(task_send_button_pressed_msg,
                                   APP_SCHEDULER_SCHEDULE_ASAP,
                                   TASK_EXEC_TIME_US_SEND_BUTTON_PRESSED_MSG);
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

    msg_t msg = *((msg_t *)data->bytes);
    uint8_t msg_size = data->num_bytes;

    if ((msg_size < sizeof(msg.id)))
    {
        /* Data is not for this application. */
        return APP_LIB_DATA_RECEIVE_RES_NOT_FOR_APP;
    }

    msg_size -= sizeof(msg.id);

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

    /* Set a periodic task to be called after DEFAULT_PERIOD_MS. */
    m_period_ms = DEFAULT_PERIOD_MS;
    App_Scheduler_addTask_execTime(task_send_periodic_msg,
                                   APP_SCHEDULER_SCHEDULE_ASAP,
                                   PERIODIC_WORK_EXECUTION_TIME_US);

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


/* =============================================================================
 * REEYAANSENSING - STANDALONE, NON-TRANSMITTING SENSOR READER (Thingy:91 X)
 *
 * APPENDED ONLY. No existing V3 code, button callback, packet, scheduler,
 * endpoint, or App_init() function calls this code.
 *
 * Requires the board's Wirepas I2C HAL and Bosch BME68x Sensor API (bme68x.c
 * linked into the application). The Bosch API build flags must be consistent
 * across bme68x.c and this file; the integer/no-FPU build is recommended.
 *
 * How it would work if called in a future change:
 *   1. First call to REEYAANSENSING(&reading) starts a real measurement
 *      and returns REEYAAN_SENSING_PENDING without blocking the mesh.
 *   2. Call again once enough time has elapsed. It returns
 *      REEYAAN_SENSING_OK and fills 'reading' with sensor measurements.
 *   3. On successful measurement it prints the sensor values to UART.
 *      It never sends a Wirepas packet.
 *
 * The BME688 supports temperature, pressure, relative humidity and gas
 * resistance. Battery voltage/current and other Thingy sensors use separate
 * devices/drivers and are intentionally not faked here.
 * ============================================================================= */

#include "board.h"
#include "i2c.h"
#include "bme68x.h"
#include "uart_print.h"  /* Sensor readings on UART; no Wirepas uplink. */

#define REEYAAN_BME688_I2C_ADDRESS  (0x76u)

typedef struct
{
    uint32_t timestamp_ms;            /* Milliseconds since device boot */
    int32_t  temperature_mC;          /* Degrees Celsius x 1000 */
    uint32_t pressure_Pa;             /* Pascals */
    uint32_t humidity_centi_percent;  /* Relative humidity percent x 100 */
    uint32_t gas_resistance_ohm;      /* Valid only if gas_valid is true */
    bool     gas_valid;
} reeyaan_sensing_reading_t;

typedef enum
{
    REEYAAN_SENSING_ERROR   = -1,
    REEYAAN_SENSING_PENDING =  0,
    REEYAAN_SENSING_OK      =  1
} reeyaan_sensing_result_e;

/* Private BME688 state; it cannot affect V3 unless REEYAANSENSING is called. */
static uint8_t m_reeyaan_bme_address = REEYAAN_BME688_I2C_ADDRESS;
static struct bme68x_dev m_reeyaan_bme;
static struct bme68x_conf m_reeyaan_bme_conf;
static struct bme68x_heatr_conf m_reeyaan_bme_heater;
static bool m_reeyaan_bme_initialized = false;
static bool m_reeyaan_measurement_pending = false;
static uint32_t m_reeyaan_measurement_ready_tick = 0u;

/* Bosch I2C callbacks use the Wirepas HAL, not Zephyr I2C. */
static BME68X_INTF_RET_TYPE reeyaan_bme_read(
    uint8_t reg_addr, uint8_t *data, uint32_t len, void *intf_ptr)
{
    (void)intf_ptr;
    if (data == NULL || len == 0u || len > 255u)
        return BME68X_E_COM_FAIL;

    i2c_xfer_t transfer = {
        .address = REEYAAN_BME688_I2C_ADDRESS,
        .write_ptr = &reg_addr,
        .write_size = 1u,
        .read_ptr = data,
        .read_size = (uint8_t)len,
        .custom = 0
    };
    return I2C_transfer(&transfer, NULL) == I2C_RES_OK ?
           BME68X_INTF_RET_SUCCESS : BME68X_E_COM_FAIL;
}

static BME68X_INTF_RET_TYPE reeyaan_bme_write(
    uint8_t reg_addr, const uint8_t *data, uint32_t len, void *intf_ptr)
{
    (void)intf_ptr;
    uint8_t tx[32];
    if (len > sizeof(tx) - 1u || (data == NULL && len != 0u))
        return BME68X_E_COM_FAIL;

    tx[0] = reg_addr;
    if (len != 0u)
        memcpy(&tx[1], data, len);

    i2c_xfer_t transfer = {
        .address = REEYAAN_BME688_I2C_ADDRESS,
        .write_ptr = tx,
        .write_size = (uint8_t)(len + 1u),
        .read_ptr = NULL,
        .read_size = 0u,
        .custom = 0
    };
    return I2C_transfer(&transfer, NULL) == I2C_RES_OK ?
           BME68X_INTF_RET_SUCCESS : BME68X_E_COM_FAIL;
}

/* Used for the Bosch driver's short register-control delays only. */
static void reeyaan_bme_delay_us(uint32_t delay_us, void *intf_ptr)
{
    (void)intf_ptr;
    app_lib_time_timestamp_hp_t deadline =
        lib_time->addUsToHpTimestamp(lib_time->getTimestampHp(), delay_us);
    while (lib_time->isHpTimestampBefore(lib_time->getTimestampHp(), deadline))
    {
        /* Bosch's short delay, not the complete sensor conversion time. */
    }
}

static bool reeyaan_bme_open_i2c(void)
{
    i2c_conf_t config = {
        .clock = 100000u,
        .pullup = BOARD_I2C_PIN_PULLUP
    };
    i2c_res_e rc = I2C_init(&config);
    return rc == I2C_RES_OK || rc == I2C_RES_ALREADY_INITIALIZED;
}

static bool reeyaan_bme_initialize(void)
{
    if (m_reeyaan_bme_initialized)
        return true;
    if (!reeyaan_bme_open_i2c())
        return false;

    m_reeyaan_bme.read = reeyaan_bme_read;
    m_reeyaan_bme.write = reeyaan_bme_write;
    m_reeyaan_bme.delay_us = reeyaan_bme_delay_us;
    m_reeyaan_bme.intf = BME68X_I2C_INTF;
    m_reeyaan_bme.intf_ptr = &m_reeyaan_bme_address;
    m_reeyaan_bme.amb_temp = 25;

    if (bme68x_init(&m_reeyaan_bme) != BME68X_OK)
        goto failure;

    m_reeyaan_bme_conf.filter = BME68X_FILTER_OFF;
    m_reeyaan_bme_conf.odr = BME68X_ODR_NONE;
    m_reeyaan_bme_conf.os_temp = BME68X_OS_2X;
    m_reeyaan_bme_conf.os_pres = BME68X_OS_1X;
    m_reeyaan_bme_conf.os_hum = BME68X_OS_16X;
    if (bme68x_set_conf(&m_reeyaan_bme_conf, &m_reeyaan_bme) != BME68X_OK)
        goto failure;

    /* Enable the gas heater so gas resistance is a REAL sensor reading.
     * This adds 100 ms of conversion time; future calls stay non-blocking.
     * Gas validity is checked separately before accepting that field. */
    m_reeyaan_bme_heater.enable = BME68X_ENABLE;
    m_reeyaan_bme_heater.heatr_temp = 300u;
    m_reeyaan_bme_heater.heatr_dur = 100u;
    if (bme68x_set_heatr_conf(BME68X_FORCED_MODE,
                              &m_reeyaan_bme_heater,
                              &m_reeyaan_bme) != BME68X_OK)
        goto failure;

    I2C_close();
    m_reeyaan_bme_initialized = true;
    return true;

failure:
    I2C_close();
    return false;
}

/*
 * Read actual sensor values and print them to UART; never transmit.
 * The caller supplies storage; it is only written after a valid measurement.
 * REEYAAN_SENSING_PENDING means call again AFTER the conversion has completed.
 *
 * NOT called by App_init(), THINGYTEST(), or any current V3 task.
 */
reeyaan_sensing_result_e REEYAANSENSING(reeyaan_sensing_reading_t *reading)
{
    if (reading == NULL)
        return REEYAAN_SENSING_ERROR;

    if (!m_reeyaan_measurement_pending)
    {
        if (!reeyaan_bme_initialize() || !reeyaan_bme_open_i2c())
            return REEYAAN_SENSING_ERROR;

        int8_t rc = bme68x_set_op_mode(BME68X_FORCED_MODE, &m_reeyaan_bme);
        I2C_close();
        if (rc != BME68X_OK)
            return REEYAAN_SENSING_ERROR;

        uint32_t conversion_us = bme68x_get_meas_dur(
            BME68X_FORCED_MODE, &m_reeyaan_bme_conf, &m_reeyaan_bme);
        conversion_us += (uint32_t)m_reeyaan_bme_heater.heatr_dur * 1000u;

        /* Wirepas coarse clock has 128 ticks per second. Round UP and
         * add two ticks of margin, without monopolizing the mesh CPU. */
        uint32_t wait_ticks = (uint32_t)(
            ((uint64_t)conversion_us * 128u + 999999u) / 1000000u) + 2u;
        m_reeyaan_measurement_ready_tick =
            (uint32_t)lib_time->getTimestampCoarse() + wait_ticks;
        m_reeyaan_measurement_pending = true;
        return REEYAAN_SENSING_PENDING;
    }

    /* Wrap-safe, valid because the conversion is much shorter than 2^31 ticks. */
    uint32_t now_tick = (uint32_t)lib_time->getTimestampCoarse();
    if ((int32_t)(now_tick - m_reeyaan_measurement_ready_tick) < 0)
        return REEYAAN_SENSING_PENDING;

    m_reeyaan_measurement_pending = false;
    if (!reeyaan_bme_open_i2c())
        return REEYAAN_SENSING_ERROR;

    struct bme68x_data raw = {0};
    uint8_t count = 0u;
    int8_t rc = bme68x_get_data(BME68X_FORCED_MODE,
                                 &raw, &count, &m_reeyaan_bme);
    I2C_close();
    if (rc != BME68X_OK || count == 0u ||
        (raw.status & BME68X_NEW_DATA_MSK) == 0u)
        return REEYAAN_SENSING_ERROR;

    reeyaan_sensing_reading_t fresh = {0};
    fresh.timestamp_ms = (uint32_t)(
        ((uint64_t)lib_time->getTimestampCoarse() * 1000u) / 128u);

    /* Handle either Bosch representation, provided bme68x.c is compiled
     * with the SAME Bosch API configuration as this file. */
#if defined(BME68X_USE_FPU)
    fresh.temperature_mC = (int32_t)(raw.temperature * 1000.0f);
    fresh.pressure_Pa = (uint32_t)raw.pressure;
    fresh.humidity_centi_percent = (uint32_t)(raw.humidity * 100.0f);
#else
    /* Integer Bosch API: T is C x100; P is Pa; RH is % x1000. */
    fresh.temperature_mC = (int32_t)raw.temperature * 10;
    fresh.pressure_Pa = raw.pressure;
    fresh.humidity_centi_percent = raw.humidity / 10u;
#endif

    fresh.gas_valid = (raw.status & BME68X_GASM_VALID_MSK) != 0u &&
                      (raw.status & BME68X_HEAT_STAB_MSK) != 0u;
    if (fresh.gas_valid)
    {
#if defined(BME68X_USE_FPU)
        fresh.gas_resistance_ohm = (uint32_t)raw.gas_resistance;
#else
        fresh.gas_resistance_ohm = raw.gas_resistance;
#endif
    }

    *reading = fresh;

    /* UART output only: no payload changes and no Shared_Data_sendData().
     * Convert the scaled integer readings to decimal strings without
     * using floating-point printf (often unavailable in embedded builds).
     */
    int64_t temp_abs_mC = (int64_t)fresh.temperature_mC;
    if (temp_abs_mC < 0)
        temp_abs_mC = -temp_abs_mC;

    UartPrint_printf("\r\n========== REEYAANSENSING ==========\r\n");
    UartPrint_printf("Timestamp:      %lu ms\r\n",
                     (unsigned long)fresh.timestamp_ms);
    UartPrint_printf("Temperature:    %s%lu.%03lu C\r\n",
                     fresh.temperature_mC < 0 ? "-" : "",
                     (unsigned long)(temp_abs_mC / 1000),
                     (unsigned long)(temp_abs_mC % 1000));
    UartPrint_printf("Pressure:       %lu Pa (%lu.%02lu hPa)\r\n",
                     (unsigned long)fresh.pressure_Pa,
                     (unsigned long)(fresh.pressure_Pa / 100u),
                     (unsigned long)(fresh.pressure_Pa % 100u));
    UartPrint_printf("Humidity:       %lu.%02lu %%RH\r\n",
                     (unsigned long)(fresh.humidity_centi_percent / 100u),
                     (unsigned long)(fresh.humidity_centi_percent % 100u));
    if (fresh.gas_valid)
        UartPrint_printf("Gas resistance: %lu ohm\r\n",
                         (unsigned long)fresh.gas_resistance_ohm);
    else
        UartPrint_printf("Gas resistance: unavailable (invalid measurement)\r\n");
    UartPrint_printf("=====================================\r\n");

    return REEYAAN_SENSING_OK;
}
