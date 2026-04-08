# CPC Paddle

![CPC Paddle Logo](files/logo.png)

A custom hardware and software project to interface a paddle controller with the Amstrad CPC using the joystick port.

## How It Works

In summary, the system reads an analog value from a potentiometer and writes it digitally to the Amstrad CPC's joystick pins. 

- **Resolution Details:** The project supports both **7-bit (0-127)** and **10-bit (0-1023)** resolutions. The **7-bit version is the default**.
- **Joystick Mapping:** In the default 7-bit mode, the data bits are written to the pins of **Joystick 2**. This is designed specifically to avoid interfering with programs or games that are using Joystick 1.
- **Fire Button:** Additionally, the paddle includes a physical "Fire" button which is connected directly to the fire button input of **Joystick 1**.

## Project Structure

This repository is divided into three main sections:

* **`hw/` (Hardware)**: KiCad project containing the schematics (`.kicad_sch`).
* **`arduino/` (Firmware)**: A PlatformIO-based Arduino project that handles the reading of the paddle controller's analog values. 
* **`sw/` (Software)**: Software and utilities for the Amstrad CPC. It includes test programs in C (`paddle.c`) and BASIC (`paddle.bas`), as well as helper Python scripts for generating AMSDOS headers and SNA snapshots (`amsdos_header.py`, `bin2sna.py`).

## Getting Started

### Hardware
A Kicad project contains the schematic. However, no pcb is needed.

**Bill of Materials:**
- Arduino Nano
- 10k Potentiometer
- Push button (Fire button)
- Switch (On / Off to avoid keypresses)
- Dupont cables
- 9 core cable and a DB9 female socket.
- 2 core cable and a (screwable) DC female socket
- Y DC cable (to get 5V from the CPC)
- 3D printed Knob [Knob](files/knob.stl). Got it from [Thingiverse](https://www.thingiverse.com/thing:6725944)
- 3D printed DB9 case [DB9 case](files/db9.stl). Got it from [Thingiverse](https://www.thingiverse.com/thing:6648306)
- Project box (100x60x25 mm)

The schematic is available at [hw/cpc_paddle.pdf](hw/cpc_paddle.pdf).

The final result looks like this:

![Front View](files/front.jpg)
![Back View](files/back.jpg)

### Firmware
The Arduino firmware is built using PlatformIO. Navigate to the `arduino/` folder and use `pio run` to build, or open it in VS Code with the PlatformIO extension to upload it to your board.

### Software
The `sw/` directory contains its own `Makefile` and `README.md` for building the CPC binaries and adding AMSDOS headers. Refer to the directory for more specific software usage instructions. Pre-built disk images are available at `sw/dist` directory.

## License
MIT license.
