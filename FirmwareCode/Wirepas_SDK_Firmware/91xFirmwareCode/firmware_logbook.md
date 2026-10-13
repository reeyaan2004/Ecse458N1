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

## 2026-10-12 - Connecting Thingy:91X to the mesh network
Tried to integrate Wirepas' API calls to send the data over the mesh network. Things got a bit messy, so I decided to use Wirepas' included firmware in `example_apps/evaluation_apps` to to get the Thingy:91X connected as a node. I set the `default_network_address ?= 1000` and the `default_network_channel ?= 3` and the `default_network_authen_key` and `default_network_cipher_key` with those sent to us by email. And set `allow_insecure_key_injection=yes`. 

Diagnostics didn't show anything particularly wrong. The output was:
```
[EVAL_APP][000000047] I: ===== CONFIG DIAGNOSTICS =====
[EVAL_APP][000000047] I: 0x001000 VALID = 0
[EVAL_APP][000000047] I: 0x0003E8 VALID = 1
[EVAL_APP][000000047] I: 0xD8D42B VALID = 1
[EVAL_APP][000000048] I: ==============================
[EVAL_APP][000000048] I: ===== STORED CONFIGURATION =====
[EVAL_APP][000000053] I: ACTUAL ADDRESS: result=5 value=0x00000000
[EVAL_APP][000000059] I: ACTUAL CHANNEL: result=5 value=0
[EVAL_APP][000000065] I: ACTUAL ROLE: result=0 value=0x52
[EVAL_APP][000000071] I: AUTH KEY STATUS = 5
[EVAL_APP][000000076] I: CIPHER KEY STATUS = 5
[EVAL_APP][000000082] I: ===== END CONFIGURATION =====
[EVAL_APP][000000088] I: NODE ADDRESS = 0xE30499D4
[EVAL_APP][000000088] I: NETWORK ADDRESS = 0x000003E8
[EVAL_APP][000000088] I: NETWORK CHANNEL = 3
[EVAL_APP][000000088] I: VALID NODE ADDRESS = 1
[EVAL_APP][000000088] I: VALID NETWORK ADDRESS = 1
[EVAL_APP][000000088] I: VALID NETWORK CHANNEL = 1
[EVAL_APP][000000088] I: CHANNEL LIMITS RESULT = 0
[EVAL_APP][000000088] I: CHANNEL RANGE = 1 to 14
[EVAL_APP][000000088] I: BEFORE CONFIG NODE: result=5 addr=0x00000000
[EVAL_APP][000000094] I: ===== AFTER CONFIGURATION =====
[EVAL_APP][000000100] I: AUTH KEY STATUS = 0
[EVAL_APP][000000106] I: CIPHER KEY STATUS = 0
[EVAL_APP][000000112] I: AUTH KEY IN BUILD = 1
[EVAL_APP][000000118] I: CIPHER KEY IN BUILD = 1
[EVAL_APP][000000123] I: CONFIG RESULT = 0
[EVAL_APP][000000123] I: BEACON CALLBACK RESULT = 0
[EVAL_APP][000000123] I: START RESULT = 0
[EVAL_APP][000000123] I: STACK STATE = 0x00
[EVAL_APP][000000257] I: BEACONS RECEIVED = 0
[EVAL_APP][000000257] I: NEIGHBOR RESULT=0 COUNT=0
[EVAL_APP][000000257] I: ROUTE RESULT=0 STATE=0 SINK=0x00000000 NEXT_HOP=0x00000000
[EVAL_APP][000001537] I: BEACONS RECEIVED = 0
[EVAL_APP][000001537] I: NEIGHBOR RESULT=0 COUNT=0
[EVAL_APP][000001537] I: ROUTE RESULT=0 STATE=0 SINK=0x00000000 NEXT_HOP=0x00000000
[EVAL_APP][000002817] I: BEACONS RECEIVED = 0
[EVAL_APP][000002817] I: NEIGHBOR RESULT=0 COUNT=0

```
The repeated `ROUTE RESULT=0 STATE=0 SINK=0x00000000 NEXT_HOP=0x00000000` indicated that the Wirepas stack and scheduler is working.The repeated diagnostic outputs indicate that the application's scheduler is operating correctly. The route-query API returns successfully (RESULT=0), but the reported route state remains 0, with no identified sink or next-hop address. Additionally, the device reports zero neighbors and has received zero beacons, suggesting that it has not discovered the existing mesh network.`CIPHER KEY IN BUILD = 1`, `AUTH KEY IN BUILD = 1` means that the keys are set within the binaries at lest. The network address is as expected for the value of "1000" in hexadecimal. The stack is starting with the value 0x00 assigned to that field. 
The exact meaning of these values can be found within Wirepas's public GitHub 5G SDK. I used V1.2.0. 

Despite successfully configuring the network parameters and initializing the Wirepas stack, the Thingy:91X remains unable to discover or connect to the existing mesh network.
The device reports zero received beacons, zero neighboring nodes, and no established route to the sink, even though the mesh network is operational and physically close to the Thingy:91X.
The exact cause remains unknown. Possible explanations include radio configuration incompatibilities, network configuration mismatches, or other issues with the device's mesh discovery process.
Further investigation into the existing network configuration and the compatibility between the Thingy:91X and the other mesh devices has been delegated to other team members.
Current status: Firmware configuration and initialization appear successful. Mesh connectivity remains unresolved.


###How to set up the applications and how to build. (For evaluation_app_thingy_test specifically)
For `evaluation_app_thingy_test`, which is my version of the official `evaluation_app` provided by Wirepas with all of my diagnostics code. The way I set it up is that I copy the `evaluation_app`, rename it to `evaluation_app_thingy_test`. Then replace the app.c currently in the folder with the one in this repo, in the folder of the same name. 

After opening it, make sure to change the config.mk file. Change the `default_network_address`, `default_network_channel` to the appropriate value. Enable `default_network_authen_key`, `default_network_cipher_key`, `allow_insecure_key_injection` and change their values to the appropriate ones.

Plug in the THingy:91X via USB and the Jegger J-Link, make sure the side switch is turned to `nRF91`.

To build the application within VSCode: `docker run --rm -v $(pwd):/home/wirepas/wm-sdk-5g -w /home/wirepas/wm-sdk-5g -ti wirepas/sdk-builder:v2.2 make app_name=evaluation_app_thingy_test target_board=pca20065` 

To flash the application: `nrfutil device recover`, then use `nrfutil device program --firmware build/pca20065/evaluation_app/final_image_evaluation_app.hex --options verify=VERIFY_READ` to flash it, then use `nrfutil device reset` to activate functionality. 

Network authentication and encryption keys are not included in this repository. Obtain the correct credentials from the supervisor email.

### How to set up the sensor sampling code

Same general steps as before. However, for this one, you have to grab the BME68X SDK from Bosch's GitHub, the put the entire folder in the same directory as the app.c
