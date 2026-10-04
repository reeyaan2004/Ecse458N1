## 2026-09-09 to 2026-09-12 — Wirepas scheduler debugging

Attempted to get a simple periodic task running using the Wirepas application scheduler. The test was only to increment/print a counter periodically over UART, independent of the sensor code.

UART was first verified separately. A while (1) loop inside App_init() successfully printed repeatedly, could call external functions, and could use a busy-wait delay based on the Wirepas time API. This confirmed that the application firmware was flashing/running correctly and that UART itself was not responsible for the scheduler failure.

A minimal scheduler task was then added using the Wirepas scheduler API (App_Scheduler_addTask_execTime()). The scheduler/task-add call returned success (0), meaning the task was successfully added, but the scheduled callback never appeared to execute. UART output from inside the callback was never observed.

Investigation then moved to SmartStack startup. startStack() returned 5, corresponding to APP_RES_INVALID_CONFIGURATION. According to the SDK, several network parameters must be configured before the stack can start, including the device role, node address, network address, and network channel.

Temporary test values were assigned for these parameters. This removed the obvious missing configuration values problem, but the scheduled periodic task still did not execute. Multiple variations of the scheduler test, including using code based closely on the official Wirepas scheduler examples, produced the same behavior: initialization code in App_init() executed, but the scheduled callback did not repeatedly run.

At this point the scheduler problem was deferred so that sensor development could continue using a simple while (1) loop. This was to prove that BME688 sensing and UART telemetry could operate independently of the scheduler.

Current status: unresolved. The application firmware, UART, timing/delay functions, and ordinary function calls are confirmed working. Scheduler task registration appeared to succeed, but scheduled callbacks were not observed to be executing. One remaining possibility to investigate is whether the Thingy:91 X requires the appropriate Wirepas DECT NR+ radio firmware configuration before the scheduler and SmartStack environment can operates normally. The DECT NR+ radio firmware had not yet been explicitly flashed/configured during these tests. The next thing to try: Flash DECT NR+ radio firmware onto Thingy:91X.


## 2026-09-12 — BME688 sensing brought up successfully

BME688 sensing was tested independently of the Wirepas scheduler using a blocking loop in App_init(). Initial Bosch driver initialization failed with BME68X_E_COM_FAIL (-2).

Direct Wirepas I²C tests confirmed that the BME688 was present at address 0x76 and returned chip ID 0x61 from register 0xD0. The alternate address 0x77 did not respond. The ADXL367 at 0x1D also responded correctly, confirming that the I²C bus itself was operational.

Debugging showed that the global bme688_address, although declared with an initializer of 0x76, contained 0x01 at runtime before sample_bme688() performed any operations. Unknown cause. Explicitly assigning bme688_address = 0x76 in App_init() resolved the problem.

After this change, bme68x_init() succeeded and the firmware produced plausible temperature, pressure, humidity, and gas-resistance measurements. Both human-readable telemetry and the raw telemetry payload are now printed over UART.

Current status: BME688 sensing works. Wirepas scheduler/network transmission remains to be debugged separately. nPM1300 battery telemetry is planned but deferred.

## 2026-10-04 — Scheduler functioning
Wirepas scheduler is working now. 
```
        if (configureNodeFromBuildParameters() != APP_RES_OK) //Fill the Node_address, Network_address and Network_channel fields
    {
        return;

    }
```
The above code is what assigns the `Node_address`, `Network_address`, `Netword_channel` fields required by the scheduler. The stack start state requires `Node_address`, `Network_address`, `Netword_channel`, `Node_role` to be set for a **mesh node**. 
The `Network_address`,`Network_Channel` are set in the `config.mk` files. **Although, I do not know where the code gets `Node_address` or `Node Role`.**

`app_lib_state_stack_state_e` is found in `util/wms_state.h`.
`app_res_e` is found in `wms_app.h` within `api/wms_app.h`.
`ConfigureNodeFromBuildParameter` is found in `util/node_configuration.h`.
`app_scheduler_res_e` is found in `libraries/scheduler/app_scheduler`.


The main reason why it didn't work before was due to the above code AND not having the NR+ Modem firmware flashed onto the Thingy:91X. After flashing the modem firmware, it worked as expected.

Also cleaned up the code by removing the testing code. 

Current status thus far:
    Sensor sampling: Functioning
    Scheduler: Functioning
    Battery Telemetry Sampling: Deferred
    Network Telemetry: Next task
    Timestamp synchronization: Queued
