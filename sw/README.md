# Amstrad CPC Analog Paddle Diagnostic Tools

Diagnostic utilities to test and calibrate analog paddle controllers.

## Files

- **`paddle.c`**: C version (CPCTelera).
- **`paddle.bas`**: BASIC version.
  
## External Tools
- **`amsdos_header.py`**: Python tool to add AMSDOS headers (128-byte). Normalizes line endings (CRLF) and adds EOF (&1A) for BASIC files.
- **`cpc_text_format.py`**: Standalone text normalization tool (CRLF/EOF). Used to convert the BASIC file to a compatible AMSDOS format.

## Building

Running `make` generates the following in `dist/`:
- **`paddle.dsk`**: Disk image with `PADDLE.BIN` (C) and `PADDLE.BAS` (BASIC).
- **`paddle.sna`**: Snapshot for quick emulator testing.

## Technical Details

The sensing logic reads specific bits from the keyboard matrix:
- **Joystick 1 (Row 9)**: Handles Fire buttons. Optionally provides **bits 7-9** for the analog value.
- **Joystick 2 (Row 6)**: Provides **bits 0-6** for the analog value.

