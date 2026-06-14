## Firmware documentation (I'm using Ubuntu 24.04.4LTS and SDK version 3.2.4)

### General prerequisites

1. Install VSCode

2. Follow the guides on installing the nRF Connect SDK here: [Official Nordic Semiconductor Install Guide](https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrf/installation/install_ncs.html)

The requirements reference to ensure proper functionality of nRF Connect SDK can be found here: [Official guide on SDK installation reprequisites](https://nrfconnectdocs.nordicsemi.com/ncs/latest/nrf/installation/recommended_versions.html#requirements)

3. Make sure you have the following extension:
	1. C/C++
	2. C/C++ DevTools
	3. C/C++ Extension Pack
	4. C/C++ Themes
	5. CMake Tools
	6. GNU Linker Map files	
	7. nRF Connect for VS Code
	8. nRF Connect for VS Code Extension Pack
	9. nRF DeviceTree
	10. nRF Kconfig
	11. nRF Terminal

### Flashing firmware onto Thingy:91X (Without J-Link)

1. Click on “nRF Connect” located on the ribbon on the left hand side of the VSCode UI.  

2. Within the “Welcome” menu, click on “Create a new application”

3. A drop down menu should appear in the center of the top edge of the UI. Click on “Copy a sample”

4. Type “Blinky Sample” and select the one that has the path “zephyr/samples/basic/blnky”

5. Pick your desired folder name

6. Under the “Applications” menu, there should be a “Add build configuration”. Select the correct board target, in this case “thingy91x/nrf9151/ns”. Click “Generate and Build”

7. Under the “Action” list, click on “build” again

8. Then, hovering the mouse over the “Actions” ribbon, on the right side of that ribbon should be a terminal symbol. Click it

9. Execute (Make sure a Thingy:91X is connected and is recognized under the “Connected Devices” list): 
~~~
nrfutil device list
~~~

10. Execute
```
nrfutil device program   --firmware build/dfu_application.zip   --serial-number THINGY91X_7B1867E7893   --traits mcuboot   --x-family nrf91   --core Application 
```
**NOTE**: The  Serial Numbber for each Thingy  is different and can be obbtained by observing the outoput of:
```
nrfutil device list
```
**NOTE**: This command executed for me with no problem running Ubuntu. Mint on the other hand failed to execute properly. This may be due to Linux not granting permission to write to serial devices connected to the computer. 

11. Firmware is flashed onto the device.


**NOTE**: This is just to get used to the workflow with a sample firmware. Once we have our own firmware, and everything is set up, only step 10 is necessary for rapid iteration. 

**NOTE**: Every time something has changed, be it the .conf file or main.c, MAKE SURE to rebuild with the “Build” button under “Actions”.

## Obtain telemetry data from environmental sensor

List of resources used for writing the environmental sensor driver:
1. [Zephyr device drivers (Driver categories used: UART, Sensor, I2C, GPIO)](https://docs.zephyrproject.org/latest/doxygen/html/group__io__interfaces.html)
2. [A global search for commands used to configure the .conj file](https://nrfconnectdocs.nordicsemi.com/ncs/latest/kconfig/index.html )
3. [Resource for learning how to write a driver (Highly recommended)](https://academy.nordicsemi.com/courses/nrf-connect-sdk-fundamentals/lessons/lesson-3-printing-messages-to-console-and-logging/topic/logger-module/?version=v3.3.0)
4. Files used for reference regarding the capabilities of the Thingy:91X:
	1. Located in:
	```~/ncs/v3.2.4/nrf/boards/nordic/thingy91x```
	2. Lis of files used as reference:
		1. thingy91x_common.dtsi
		2. thingy91x_nrf9151_common.dtsi
		3. thingy91x_nrf9151common-pinctrl.dtsi

## Firmware Architecture Justification

The driver for the  Thingy:91X was written using standard Zephyr API functions  rather than custom bare-metal implementation was due to the following factors:
1. ##### Standardization and portability:
	- Zephyr’s hardware abstraction layer provides a consistent API, thus making the code base portable across hardware platforms.
 
2. ##### Reliability::
	- Zephyr’s API provides pre-written and rigorously tested kernel functions that ensure optimized performances and reduce the chances of bugs. 

3. ##### Maintainability:
	- Relying on well-documented RTOS functions significantly streamlines the development process and makes writing code, changes and maintenance easier. 

#### Delayayable Work Queue vs main() loop

Instead of running the sampling logic inside a dedicated thread or blocking the main() loop, the system utilizes Zephyr's System Workqueue via k_work_delayable.

Rationale and Benefits:
1. **Memory (SRAM) Conservation**: Every dedicated thread in Zephyr requires its own allocated memory stack. By submitting the sampling task to the pre-existing, kernel-managed System Workqueue, the firmware avoids reserving an exclusive memory stack, significantly saving RAM. 
2. **Optimized Deep Sleep. Maximizing Battery life**: By relying on the delayable work queue, the kernel knows exactly when the next sample is due. This allows the device's CPU to enter a low-power deep sleep state (Tickless Idle) between samples, maximizing battery life.
3. **Frees up the main() thread**: Allows the main() thread to execute other, time-sensitive, critical work without a sampling loop taking up the thread. 

Tradeoffs:
1. **Execution Jitter**: Due to the System Workqueue being shared with other kernel subsystems and drivers, the strict sampling interval might not perfectly align if another process in executing at the same time the sampling task fires. 

#### Producer-Consumer Model
The telemetry subsystem uses a Producer-Consumer architecture with a Zephyr Message Queue ```k_msgq```, explicitly avoiding a traditional monolithic ```while(1)``` loop. This choice decouples the deterministic sensor sampling (Producer) from the non-deterministic networking operations (Consumer).

Rationale and Benefits:
1. **Data Resilience**: Network transmission via DECT NR+ may experience unpredictable latence or network dropouts. The message queue allows the device to buffer up to as many samples as its RAM can hold (up to 50 samples as a default, at a sampling speed of 2 seconds between samples, this allows for 100 seconds). If the network stalls or drops, the sampler continues running seamlessly until the SRAM is filled, in which case the latest sample is dropped, and the queue is drained once the connection recovers, preventing data loss.	

Tradeoff:
1. **Memory (SRAM) Overhead**: Allocating space to allow a queue consumes significant amounts of SRAM compared to a simple ```while (1)``` loop. 

#### Telemetry data processing offload
The system architecture deliberately offloads complex data conputation —such as calculating the final Air Quality Index (AQI) or determining precise Battery percentages—to a remote, self-hosted server. The Thingy:91X functions strictly as a raw data telemetry node, transmitting unprocessed sensor values (e.g., raw gas resistance in ohms, raw battery voltage/current) rather than computing the final metrics locally.

Rationale and Benefits:
1. **Reduces Power Consumption**: Executing floating-point math or battery discharge models requires the CPU to remain in an active state for extended periods and perform computationally heavy tasks. By delegating these tasks to the server, it reduces active CPU time to an absolute minimum. 
2. **Reduces firmware footprint**: The compuational code and libraries take up significant Flash and SRAM. Offloading these allows for space for critial firmware functions or a larger telemetry queue. 

Tradeoffs:
1. **Increased Payload Size**: Now, the Thingy:91X has to send raw sensor values that include many more data points than a single battery percentage or air quality number. 

#### DECT NR+ radio/network initialization
Unlike standard cellular firmware where network management is offloaded entirely to the modem, this application utilizes the DECT NR+ physical layer. Establishing a DECT radio link and negotiating an IPv6 address requires an asynchronous setup period.

To prevent race conditions where the application layer attempts to create an MQTT socket before the network interface is ready, this firmware implements an event-driven synchronization lock using Zephyr's ```net_mgmt``` API.

How it works:
1. A hardware semaphore (```network_ready_sem```) suspends the main application thread during boot.
2. A background event handler listens specifically for the ```NET_EVENT_IPV6_ADDR_ADD``` event from the DECT network interface.
3. Once the IPv6 address is bound, the handler releases the semaphore, instantly waking the main thread to proceed with MQTT initialization.

Advantages: Guarentees network stability

#### IPv6 on the DECT NR+ architecture
JSON telemetry via MQTT is transmitted via DECt NR+. While the physical transmission medium utilizes the DECT NR+ standard (via the Nordic DECT PHY binary) rather than traditional LTE-M or Wi-Fi, the application layer remains completely hardware-agnostic.
1. DECT NR+ has native integration of IPv6

#### Kconfig file and overlay-us.conj
overlay-su.conj is used to set the DECT NR+ radio to transmit at North America regulator approved frequency and power. 
Kconfig is needed to define the custom variables of CARRIER and TX_POWER needed for overlay-us.conj as these variables to not exist by default. 

## With regards to the .overlay file:
A custom device tree overlay was created to activate the environmental sensor nodes on the Thingy:91X. By default, certain I2C sensor nodes are disabled in the base board definition to save power. The overlay explicitly sets```status = “okay”``` for these nodes on i2c2 and the bme680 sensor to activate them. 

The hardware configuration for this application relies on a custom device tree overlay [.overlay] to modify the default board definitions provided by the nRF Connect SDK. The base device tree files—specifically **thingy91x_common.dtsi**, **thingy91x_nrf9151_common.dtsi**, and **thingy91x_nrf9151common-pinctrl.dtsi** located in the SDK board directory—establish the baseline physical pin routing, multiplexing, and default power states for the Thingy:91X. To conserve power, many sensor nodes are disabled by default in these base files. The application-specific .overlay file is utilized to explicitly override these defaults [e.g., setting status = "okay"] and enable the required I2C buses and interrupt pins for the environmental sensors. TLDR: Inheritance and Overriding.

**NOTE**: Make sure to put the overlay file in the project root directory and select it in the build configuration. 
