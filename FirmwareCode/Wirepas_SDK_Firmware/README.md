# Wirepas SDK Firmware

### Justification

Zephyr RTOS provides a strong platform for developing firmware for the Thingy:91X. However, we found that Zephyr and the Wirepas SDK cannot operate together due to conflicts in resource management, priority, and runtime behavior.

Although the logic developed in the original Zephyr firmware remains applicable, the firmware must be rewritten in C using the APIs provided by the Wirepas SDK (`wm-5g-sdk` V1.2.0). This allows us to preserve the existing application logic while integrating it properly with the Wirepas Mesh network.

### Producer-Consumer Architecture and Circular Buffer

To separate data sampling from network transmission, we use a producer-consumer architecture. The producer is responsible for collecting measurement samples, while the consumer retrieves those samples and sends them over the Wirepas Mesh network using DECT NR+.

Separating these responsibilities allows data collection and transmission to operate independently. For example, if the network is temporarily unavailable, the producer can continue collecting measurements without waiting for the consumer to successfully transmit them.

To support this architecture, measurements are stored in a fixed-size circular buffer. The buffer currently holds up to 50 samples, although this capacity may be adjusted in the future. During a temporary network outage, the buffer allows the producer to continue collecting data until transmission can resume.

A circular buffer was chosen because its memory can be allocated once at initialization as a contiguous block. This avoids dynamic memory allocation during normal operation, reducing both runtime complexity and memory-management overhead. The buffer is managed using head and tail indices: new samples are written at the head, while the consumer reads samples from the tail. When the buffer reaches capacity, its behavior can be defined to either reject new samples or overwrite the oldest stored samples.

If the buffer reaches capacity, new measurements overwrite the oldest untransmitted samples. Since the system is intended to provide current measurement data rather than guarantee storage of every individual sample, retaining the most recent measurements is more useful than preserving stale data from the beginning of a prolonged network outage.

This does mean that samples may be lost if the network remains unavailable longer than the buffer can accommodate. However, once connectivity is restored, the consumer can resume transmission using the most recent available measurements rather than processing an increasingly outdated backlog.

#### Reasons it might not work/Not as useful
While the circular buffer provides a useful way to decouple the producer and consumer, its value as long-term storage is more questionable. The primary benefit of the buffer is that sampling does not need to wait for network transmission; the producer can continue collecting measurements independently while the consumer handles transmission at its own rate. This separation is particularly useful during short periods of network congestion or temporary loss of connectivity.

<u>However, retaining a large backlog of environmental measurements may not always be useful.</u> If connectivity is lost for an extended period, older samples may be significantly less relevant by the time the network becomes available again. Attempting to transmit the entire backlog would also require the consumer to send packets more frequently than during normal operation in order to catch up, increasing radio activity and therefore power consumption.

If preservation of this short-term history is considered important, the consumer could operate using two transmission intervals: a normal interval when the buffer contains little or no backlog, and a shorter catch-up interval when multiple samples are waiting to be transmitted. Sampling would continue independently during this process. Alternatively, if current environmental conditions are considered more important than historical measurements, the buffer can remain relatively small and overwrite its oldest samples once full. Another option can be making the sampling and transmission work in lockstep. 

As of now, the buffer should therefore primarily be considered a mechanism for allowing the producer and consumer to operate asynchronously rather than as a means of providing reliable long-term data storage.

## Note
The buffering strategy described here reflects the current firmware design and may change as implementation and testing progress.


## Building the application:
1. Get Wirepas's SDK installed. 
2. Build Wirepas's included sample applications with: `docker run --rm -v $(pwd):/home/wirepas/wm-sdk-5g -w /home/wirepas/wm-sdk-5g -ti wirepas/sdk-builder:v2.2 make app_name=custom_app target_board=pca20065`
3. Go to the built application location, copy paste it and change the name to whatever you'd like.
4. Grab the app.c file from the repo for the firmware.
5. change the makefile by filling up the empty fields with: 
```
SRCS += $(APP_SRCS_PATH)bme68x/bme68x.c
INCLUDES += -I$(APP_SRCS_PATH)bme68x
CFLAGS += -DBME68X_DO_NOT_USE_FPU

```
6. Grab Bosch's BME68x's API files here: [GitHub](https://github.com/boschsensortec/BME68x_SensorAPI). The files needed are: bme68x.c, bme68x.h, bme68x_defs.h.
7. Put them into a folder called bme68x within `~/wm-sdk-5g/source/example_apps/NAME_YOU_WROTE_HERE`
8. Build with: `docker run --rm -v $(pwd):/home/wirepas/wm-sdk-5g -w /home/wirepas/wm-sdk-5g -ti wirepas/sdk-builder:v2.2 make app_name=ENTER_NAME_YOU_WROTE_HERE target_board=pca20065`
9. the flashable .hex file should be in: `~/wm-sdk-5g/build/pca20065/NAME_YOU_WROTE_HERE/final_image_NAME_OF_APP_app.hex`
