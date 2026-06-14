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

### Obtain telemetry data from environmental sensor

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

### Firmware Architecture Justification

The driver for the  Thingy:91X was written using standard Zephyr API functions  rather than custom bare-metal implementation was due to the following factors:
1. ##### Standardization and portability:
	- Zephyr’s hardware abstraction layer provides a consistent API, thus making the code base portable across hardware platforms.
 
2. ##### Reliability::
	- Zephyr’s API provides pre-written and rigorously tested kernel functions that ensure optimized performances and reduce the chances of bugs. 

3. ##### Maintainability:
	- Relying on well-documented RTOS functions significantly streamlines the development process and makes writing code, changes and maintenance easier. 


### With regards to the .overlay file:
A custom device tree overlay was created to activate the environmental sensor nodes on the Thingy:91X. By default, certain I2C sensor nodes are disabled in the base board definition to save power. The overlay explicitly sets```status = “okay”``` for these nodes on i2c2 and the bme680 sensor to activate them. 

The hardware configuration for this application relies on a custom device tree overlay [.overlay] to modify the default board definitions provided by the nRF Connect SDK. The base device tree files—specifically **thingy91x_common.dtsi**, **thingy91x_nrf9151_common.dtsi**, and **thingy91x_nrf9151common-pinctrl.dtsi** located in the SDK board directory—establish the baseline physical pin routing, multiplexing, and default power states for the Thingy:91X. To conserve power, many sensor nodes are disabled by default in these base files. The application-specific .overlay file is utilized to explicitly override these defaults [e.g., setting status = "okay"] and enable the required I2C buses and interrupt pins for the environmental sensors. TLDR: Inheritance and Overriding.

**NOTE**: Make sure to put the overlay file in the project root directory and select it in the build configuration. 
