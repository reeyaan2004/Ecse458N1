#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <stdio.h>
#include <zephyr/sys/printk.h>
int main(void)
{

    /*Get the battery telemetry data. Voltage, Current, Temperature*/
    const struct device *charger = DEVICE_DT_GET(DT_NODELABEL(npm1300_charger));

    if (!device_is_ready(charger)) {
        printk("nPM1300 charger device not ready!\n");
        return 0;
    }
    /*-------------------------------------------------------------------------------------------------*/
    /*-------------------------------------------------------------------------------------------------*/
    /*-------------------------------------------------------------------------------------------------*/



    /* Fetch the BME680 device from the Device Tree */
    const struct device *const bme680_dev = DEVICE_DT_GET_ANY(bosch_bme680);

    if (bme680_dev == NULL) {
        printk("Error: No BME680 device found in the device tree.\n");
        return 0;
    }

    if (!device_is_ready(bme680_dev)) {
        printk("Error: Device %s is not ready.\n", bme680_dev->name);
        return 0;
    }

    printk("Found environmental sensor: %s\n", bme680_dev->name);
    printk("Starting data sampling...\n\n");

    while (1) {
        struct sensor_value temp, press, humidity, gas;

        /* Fetch the latest data from the sensor */
        sensor_sample_fetch(bme680_dev);

        /* Read the specific channels */
        sensor_channel_get(bme680_dev, SENSOR_CHAN_AMBIENT_TEMP, &temp);
        sensor_channel_get(bme680_dev, SENSOR_CHAN_PRESS, &press);
        sensor_channel_get(bme680_dev, SENSOR_CHAN_HUMIDITY, &humidity);
        sensor_channel_get(bme680_dev, SENSOR_CHAN_GAS_RES, &gas);

        /* * Zephyr's sensor_value struct uses two integers: 
         * val1 (integer part) and val2 (fractional part in millionths).
         */
        printk("Temperature:    %d.%06d °C\n", temp.val1, temp.val2);
        printk("Pressure:       %d.%06d kPa\n", press.val1, press.val2);
        printk("Humidity:       %d.%06d %%\n", humidity.val1, humidity.val2);
        printk("Gas Resistance: %d.%06d Ohms\n", gas.val1, gas.val2);
        printk("-----------------------------------\n\n");

        /*-------------------------------------------------------------------------*/
        /*-------------------------------------------------------------------------*/
        /*-------------------------------------------------------------------------*/
        
        struct sensor_value voltage, current, tempBattery;
    
        // Fetch the latest measurements from the PMIC
        sensor_sample_fetch(charger);

        // Read the specific sensor channels
        sensor_channel_get(charger, SENSOR_CHAN_GAUGE_VOLTAGE, &voltage);
        sensor_channel_get(charger, SENSOR_CHAN_GAUGE_AVG_CURRENT, &current);
        sensor_channel_get(charger, SENSOR_CHAN_GAUGE_TEMP, &tempBattery);

        // The sensor_value struct uses val1 for the integer part and val2 for the fractional part (millionths)
        printk("Battery Voltage: %d.%06d V\n", voltage.val1, voltage.val2);
        printk("Battery Current: %d.%06d A\n", current.val1, current.val2);
        printk("Battery Temperature: %d.%06d °C\n", tempBattery.val1, tempBattery.val2);
        printk("-----------------------------------\n\n");



        /* Sleep for 2 seconds before the next reading */
        k_sleep(K_SECONDS(2));
    }

    return 0;
}

