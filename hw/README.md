# Hardware Parts

- There are 2 options to create the dongle with:
1. Arduino Nano + Arduino modules
1. Custom Board (not fully finished as the PCB design is missing, electronics schema is done)

Both versions are described bellow:

## Arduino Modules

- Project was developed on Arduino Nano due to its small dimensions and the fact, that the project itself does not need a powerfull chip nor many of I/O pins.
- Used Arduino: [Link](https://store.arduino.cc/en-cz/products/arduino-nano) (It's possible to use even cheaper clones of Arduino Nano, tested on: [Link](https://www.gme.cz/v/1508606/nano-v30-r3-klon-vyvojovy-kit-arduino))

### Used Arduino modules

- Adjustable step-down converter for the Nano VIN supply.
- [MCP2515 CAN module](https://www.elektor.com/products/can-module-mcp2515) with a CAN transceiver. The sketches assume an 8 MHz MCP2515 crystal.

### Connection Diagram

**Check the power source first.** Owners report that the diagnostic connector can stay live with the ignition off ([#9](https://github.com/DKey96/T7-ABS-Dongle/issues/9), [#17](https://github.com/DKey96/T7-ABS-Dongle/issues/17)). This can drain the battery. Verify the pinout and switched power on your exact bike before using the diagram. If the connector stays live, use a suitably fused ignition-switched supply for the converter instead. The six-pin drawing does not establish a four-pin pinout.

**Measure the converter output before connecting the Nano.** The diagram uses approximately **7.6 V at VIN**. The [classic Nano specifications](https://store.arduino.cc/products/arduino-nano) list a 7–12 V input range. Keep the converter output off the 5 V pin.

![Nano and MCP2515 wiring with the converter set to about 7.6 V at VIN](tenere700-abs-nano.png)

Diagram updated by [random1781 in issue #14](https://github.com/DKey96/T7-ABS-Dongle/issues/14).

## Custom Board

- The custom board schematic can be found here: [LINK](https://pro.easyeda.com/editor#id=2c3883b7eb234de3a114e8534fa8c1fe)
- It is an [easyEDA](https://easyeda.com/) project.

### What is working

- Schematic by itself is correct, tested on homemade PCB soldered by hand.

### What is missing

- Missing is the final version of the PCB as I had troubles with ordering the elements on the board. Anyone who knows how to properly order them is welcome to do so under one rule: THE BOARD NEEDS TO BE SHARED WITH EVERYONE.

### Electrical components

- [MCP2515](https://www.lcsc.com/product-detail/CAN-Controllers_Tokmas-MCP2515-I_C5250735.html) - The MCP2515 is a stand-alone CAN controller that interfaces with microcontrollers via SPI to enable communication over CAN networks, supporting data rates up to 1Mbps.

- [MCP2551](https://www.lcsc.com/product-detail/CAN-Transceivers_Microchip-Tech-MCP2551-E-SN_C635953.html) - The MCP2551 is a high-speed CAN transceiver that converts signals between a CAN controller and the CAN bus, supporting up to 1Mbps and providing EMI protection.

- [Atmega328P-AU](https://www.lcsc.com/product-detail/Microcontrollers--MCU-MPU-SOC-_Microchip-Tech-ATMEGA328P-AU_C14877.html) - The Atmega328P-AU is an 8-bit microcontroller with 32KB flash memory, used in embedded systems like Arduino, and supports up to 20MHz clock speeds with external crystals.

- [LM2575-5.0](https://www.lcsc.com/product-detail/DC-DC-Converters_Microchip-Tech-LM2576-5-0WU_C641104.html) - The LM2575-5.0 is a 5V fixed-output step-down voltage regulator capable of delivering up to 1A, with high efficiency and built-in protection features.

- [16MHz Crystal](https://www.lcsc.com/product-detail/Crystals_TAITIEN-Elec-XIHCELNANF-16MHZ_C295075.html) - A 16MHz Crystal generates a precise clock signal for microcontrollers, ensuring stable timing for applications like communication and embedded systems.

- Resistor's, capacitor's and inductor's values are in the schema on EasyEda (link above)
