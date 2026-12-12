# Arduino Nano firmware

## Choose one sketch

Each file is a complete program. Copy only the chosen file into a folder with the same name as the file without `.ino`. For example, use `euro5_mono/euro5_mono.ino`.

| Variant | File |
| --- | --- |
| Euro 4 monochrome | [abs_dongele_sw_tenere_EURO_4_monochromatic.ino](abs_dongele_sw_tenere_EURO_4_monochromatic.ino) |
| Euro 5 monochrome | [euro5_mono.ino](euro5_mono.ino) |
| Euro 5 TFT | [abs_dongle_sw_tenere_EURO_5_lcd.ino](abs_dongle_sw_tenere_EURO_5_lcd.ino) |

Compatibility with the [2021 US model](https://github.com/DKey96/T7-ABS-Dongle/issues/17) is unconfirmed. Review the [power supply notes](../hw/README.md#connection-diagram) before connecting hardware.

## Build and upload

1. Install the [Arduino IDE](https://www.arduino.cc/en/software), **Arduino AVR Boards** and [mcp_can by Cory J. Fowler](https://github.com/coryjfowler/MCP_CAN_lib). The Nano builds were checked with AVR Boards 1.8.6 and mcp_can 1.5.1.
2. Open the selected sketch and choose **Tools > Board > Arduino AVR Boards > Arduino Nano**.
3. In **Tools > Processor**, choose **ATmega328P** for original Nano boards bought in 2018 or later. Earlier boards use **ATmega328P (Old Bootloader)**. Third-party boards can differ. See [Arduino's processor guide](https://support.arduino.cc/hc/en-us/articles/4401874304274-Select-the-right-processor-for-Arduino-Nano).
4. Click **Verify**. If the compiler reports multiple definitions of `setup` or `loop`, check that the sketch folder contains only one program.
5. Connect the Nano over USB, select its port under **Tools > Port**, then click **Upload**. If the port is missing, check the USB data cable. For a sync error, check the processor and bootloader selection.
6. Open **Tools > Serial Monitor** at **115200 baud** to read the diagnostics.

## World Raid restart diagnostics

The [2022 World Raid kill-switch issue](https://github.com/DKey96/T7-ABS-Dongle/issues/12) remains unverified. The TFT sketch only saves recognized modes. It still honors an ABS-on report (`0x01`), including during restart. The transmit count describes what the CAN library returned. It cannot confirm which mode the ECU selected.

For a restart report, capture the serial log from mode selection through restart. Include the bike model, firmware revision, saved byte, send counts and timestamped status changes. If available, include a time-aligned CAN trace of `0x268`, `0x226` and `0x2A0` with frame lengths and payloads. The serial log can miss frames during delays.

## Host tests

Run `python3 -m unittest discover -s tests -v` from the repository root with Python 3 and Clang++ or G++. The harness runs each sketch with simulated CAN, time and EEPROM. It does not validate the bike's behavior.
