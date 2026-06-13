#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <stdio.h>
#include <zephyr/sys/printk.h>
int main(void)
{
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
        printk("-----------------------------------\n");

        
        /* Sleep for 2 seconds before the next reading */
        k_sleep(K_SECONDS(2));
    }

    return 0;
}

