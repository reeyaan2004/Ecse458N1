# Wirepas SDK Firmware

## Flashing order of operation
OK, so apparently, after flashing the thingy:91x, make sure to use device reset to get it going.

So order of operation for flashing:

WITHIN VSCODE:
If it's not the first time you're building the application: docker run --rm   -v $(pwd):/home/wirepas/wm-sdk-5g   -w /home/wirepas/wm-sdk-5g   -ti wirepas/sdk-builder:v2.2   make app_name=thingy_app target_board=pca20065 clean

then: docker run --rm -v $(pwd):/home/wirepas/wm-sdk-5g -w /home/wirepas/wm-sdk-5g -ti wirepas/sdk-builder:v2.2 make app_name=thingy_app target_board=pca20065


In a terminal: 
First, open `picocom -b 115200 /dev/ttyACM0`

Then: `nrfutil device program     --firmware final_image_thingy_app.hex     --serial-number 802008495     --options verify=VERIFY_READ,chip_erase_mode=ERASE_ALL`

Then: `nrfutil device reset     --serial-number 802008495     --reset-kind RESET_PIN`

If the flashing bricks because of nrf9151 protections: `nrfutil device recover --serial-number 802008495`

For every new firmware flash: Recover, Program, Reset. 


## Scheduling  
### Things that did work
    Printing to UART
    From within `App_init()` with a `while (1)` loop, it shows that the firmware was indeed flashing and running correctly and printing to UART
    From within `App_init()`, with a `while (1)` loop, it shows that it can call an external function just fine
    From within `App_init()`, with a `while (1)` loop, the `delay_ms` function by taking the Wirepas example of a busy-wait delay from `api/wms_time.h`, the print function executed once every second. 

### Things that didn't work
    The moment the scheduler is involved, it prints everything in `App_init()` just fine but fails to call the function in a loop as specified. Specifically, the Stack failed to start with a return code of `startStack result = 5` which corresponds to `APP_RES_INVALID_CONFIGURATION = 5`. From the SDK, Wirepas states that `startStack()` requires at least 4 things to be configured: Device role, Node Address, Network Address, and Network Channel. 
    Even after specifying these values, the scheduler still does not appear to execute scheduled tasks. It may be a problem with the radio not flashed with the DECT-2020 radio??????????????????????????????????? 
    Possible issue being that the required DECT NR+ radio has been incorrectly set up (i.e. did not flash it).

    

## BME688 sensor telemetry code

### Things that didn't work. 
    As established above, the scheduler is not functioning at the moment. So use `while (1)` to test sensor sampling
    
    BME688 address wasn't correct at runtime. It was unexpectedly 0x01 instead of 0x76, despite being declared as `static uint8_t bme688_address = 0x76;`. When debugging, it showed then the variable was already 0x01 upon `sample_bme688()` being executed, before `memset()` or `I2C_init()`  were called.
    
    Had to specify the address at run time in `App_init()` with `bme688_address = 0x76;`. Current reason for why this is is unknown. 
    
    
### Things that did work 
    Direct I2C testing confirmed that the BME688 responds at address 0x76 and returns chip ID 0x61 from register 0xD0. After fixing the runtime address issue, bme68x_init() succeeded and the firmware successfully produced temperature, pressure, humidity, and gas-resistance telemetry. Both human-readable values and the raw telemetry bytes can now be printed over UART.


## Byte field
    The ARM processor the Thingy:91X uses is using Little Enddian system. So take that into account for decoding code. For example. 
```
import struct

hex_str = "67 57 00 00 14 00 00 00 DC 69 00 00 94 8A 01 00 C1 11 00 00 9C 76 01 00 00 00 00 00 00 00 00 00 00 00 00 00 "
raw_bytes = bytes.fromhex(hex_str.replace(" ", ""))
values = struct.unpack("<9i", raw_bytes)  # "<" = little-endian, "9i" = nine int32s
print(values)
```
