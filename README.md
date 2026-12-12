# Tenere 700 ABS Dongle

- This project is all about development of ABS Dongle (memory) for Yamaha Tenere 700 2023 onwards.

## Structure of the project

- src &#8592; Module contains multiple versions of ABS Dongle SW, which handles whole CAN-bus manipulation and control.
- hw &#8592; Module contains information about used hardware, electronic components and schematics for a custom board

### src module

See the [firmware guide](src/README.md) to choose one of the three Arduino Nano sketches and run the host tests. Review the [power supply notes](hw/README.md#connection-diagram) before connecting hardware.

### hw module

- This module contains list of Arduino modules used in combination with Arduino Nano, and electronic components + schematic used for development of custom board which can be direct replacement for other ABS dongles.

## License

See the [LICENSE](LICENSE) file for the project license.
