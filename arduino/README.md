# CPC Paddle Setup - Arduino Firmware

This directory contains the firmware for the CPC Paddle project. The project is set up using [PlatformIO](https://platformio.org/).

## Prerequisites

To build and upload the firmware, you will need:
- [Visual Studio Code](https://code.visualstudio.com/) with the [PlatformIO IDE extension](https://platformio.org/install/ide?install=vscode), OR
- The [PlatformIO Core CLI](https://docs.platformio.org/en/latest/core/index.html).

## Building the Firmware

If you are using the VS Code extension, you can build the project by clicking the **Build** (checkmark) button in the PlatformIO toolbar at the bottom.

If you are using the CLI, navigate to this directory and run:

```bash
pio run
```

## Uploading to the Board

To upload the compiled firmware to your microcontroller:

1. Connect your board via USB.
2. Click the **Upload** (right arrow) button in the PlatformIO toolbar, OR run the following CLI command:

```bash
pio run -t upload
```

## Project Structure

- `src/`: Contains the main source code (`main.cpp`).
- `include/`: For custom header files.
- `lib/`: For project-specific custom libraries.
- `platformio.ini`: PlatformIO configuration file (board, framework, monitor speed, etc.).
