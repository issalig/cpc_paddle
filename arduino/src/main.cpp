// Digital Paddle for Amstrad CPC
// Description: Reads an analog potentiometer and sets joystick bits with the digital value.
// Author: issalig
// Date: April 2026
// License: MIT License

// Joystick pinout (from the outside of CPC)
//  _______________
// | 1  2  3  4  5 |
// |  6  7  8  9   |
//  \_____________/

// Pin  Function
// 1 	  Up
// 2 	  Down
// 3 	  Left
// 4 	  Right
// 5 	  Fire 3 (undoc)
// 6 	  Fire 2 (default)
// 7 	  Fire 1 (extra)
// 8 	  COM1 (keyboard row 9) (open-collector)
// 9 	  COM2 (keyboard row 6) (open-collector)

// Default and recommended paddle resolution is 7 bits (0-127) using Joystick 2 (COM2).
// 7 bit mode
//   - Sends bits 0-6 via "Up/Down/Left/Right/F2/F1/F3" using COM 2
// 10 bit mode (full ADC resolution 0-1023, last 2 bits can be noisy)
//   - Also sends bits 7,8,9 via "Up/Down/Left" (Pins 1,2,3) using COM 1

// Arduino -> Amstrad CPC Joystick Port
// D8  -> Pin 1 CPC (Up)      (PORTB bit 0) 
// D9  -> Pin 2 CPC (Down)    (PORTB bit 1)
// D10 -> Pin 3 CPC (Left)    (PORTB bit 2)
// D11 -> Pin 4 CPC (Right)   (PORTB bit 3)
// D4  -> Pin 6 CPC (Fire 2)  (PORTD bit 4)
// D5  -> Pin 7 CPC (Fire 1)  (PORTD bit 5)
// D6  -> Pin 5 CPC (Fire 3)  (PORTD bit 6)

// Sync Signals (Interrupts):
// Pin 8 CPC (COM 1) -> D2 (Arduino - INT0) (Only used in 10-bit mode)
// Pin 9 CPC (COM 2) -> D3 (Arduino - INT1)

// Potentiometer:
// Center pin -> A0 (Arduino)
// Outer pins -> GND (Left) and 5V (Right) (from Arduino)

// ON/OFF Switch:
// D12 (Arduino) -> GND (to disable the firmware)

// External joystick 1 fire button:
// An external button can be connected to Fire2 and COM1. No connections to the Arduino are required.

// To read joystick 1/2, the CPC pulls COM1/COM2 LOW.
// A pressed button routes the LOW signal back to the CPC and is detected as a keypress.

// Some considerations about this design:
// We will not use digitalWrite(pin, HIGH) for a non-pressed button. It can damage the AY chip.
// Instead, we will emulate open-collector outputs
// - Non-pressed button: Set the pin as INPUT and write LOW to PORT
//   -  (pinMode(pin, INPUT) -> DDRx=0 and PORTx=0) -> Pin is High Impedance (Floating, Not Pressed)
// - Pressed button: Set the pin as OUTPUT and write LOW (0V) to pull the line down.
//   -  (pinMode(pin, OUTPUT) and digitalWrite(pin, LOW)) -> DDRx=1 and PORTx=0 -> Pin outputs 0V (Pressed)
// Also we will use direct port manipulation (PORTx, DDRx) instead of digitalWrite() for speed.


// 1. ISRs (Interrupts):
//    Using hardware interrupts on CHANGE ensures instant reaction to COM1/COM2:
//    we inject data when COM goes LOW, and we release the bus the exact moment COM goes HIGH.
//
// 2. DIRECT PORT MANIPULATION:
//    digitalWrite() is slow. Writing directly to AVR registers (DDRx, PORTx, PINx)
//    is faster and allows parallel writes to multiple pins at once.
//    - DDRx (Data Direction): We flip this to INPUT (0) or OUTPUT (1).
//    - PORTx (Data Reg): If DDRx=1, PORTx=1 outputs 5V, PORTx=0 outputs 0V. 
//                        If DDRx=0, PORTx=1 enables pull-up, PORTx=0 floats.
//      * We set PORTx=0 in setup() and only touch DDRx in the ISR to toggle
//        between 'Floating' (Not Pressed) and '0V' (Pressed).
//    - PINx (Input Reg): Used to instantly read physical voltage (e.g. if COM is LOW).
//    - _BV(bit): Fast macro that shifts 1 to the left by 'bit' positions: (1 << bit).
//
// 3. BIT MASKS:
//    - PORTB covers D8-D13 (the two high bits 6 & 7 map the crystal and are not usable). 
//      Mask 0xF0 (binary 1111 0000) limits the changes only to bits 0-3 (D8-D11).
//    - PORTD covers D0-D7. Mask 0x8F (binary 1000 1111) allows editing precisely 
//      bits 4, 5, 6 (D4-D6) without affecting the adjacent USB serial (D0/D1) 
//      or interrupts (D2/D3).
// ==============================================================================


#include <Arduino.h>

// RESOLUTION CONFIGURATION AND PORTS:
// Choose EXACTLY ONE of the following modes:
//#define USE_10_BIT_MODE // Full 10 bits (0-1023): Joystick 2 (bits 0-6) + Joystick 1 Up, Down, Left (bits 7-9)
#define USE_7_BIT_MODE  // 7 bits (0-127): Only Joystick 2 (bits 0-6)

volatile uint8_t joy1_b_mask = 0; // Mask for D8-D11 during COM1
volatile uint8_t joy1_d_mask = 0; // Mask for D4-D6 during COM1
volatile uint8_t joy2_b_mask = 0; // Mask for D8-D11 during COM2
volatile uint8_t joy2_d_mask = 0; // Mask for D4-D6 during COM2

// Pin para deshabilitar el firmware si se conecta a GND
const int DISABLE_PIN = 12;

#ifdef USE_10_BIT_MODE
void isr_com1();
#endif
void isr_com2();

void setup() {
#ifdef USE_10_BIT_MODE
  pinMode(2, INPUT_PULLUP); // D2 connected to COM 1
#endif
  pinMode(3, INPUT_PULLUP); // D3 connected to COM 2
  
  // Use CHANGE interrupts to detect both LOW (CPC reading) and HIGH (CPC finished reading)
  // Note: digitalPinToInterrupt(2) binds to hardware INT0, and (3) binds to INT1
#ifdef USE_10_BIT_MODE
  attachInterrupt(digitalPinToInterrupt(2), isr_com1, CHANGE);
#endif
  attachInterrupt(digitalPinToInterrupt(3), isr_com2, CHANGE);

  // Open-Collector Emulation:
  // We want to output LOW when the pin is switched to OUTPUT mode.
  PORTB &= 0xF0;     // Bits 0,1,2,3 (D8 to D11) to 0V
  PORTD &= 0x8F;     // Bits 4,5,6 (D4 to D6) to 0V
  
  // Start with floating bus (released/high impedance)
  DDRB &= 0xF0; 
  DDRD &= 0x8F;

  // Configure switch disable pin
  pinMode(DISABLE_PIN, INPUT_PULLUP);

  // Bits 0, 1, 2 of ADCSRA control the prescaler
  // Default is 128 (0x07) (110 us). 
  // Set it to 16 (0x04) (16 us). Keep bit 2, clear bits 0 and 1.
  // Since we only use 7 or 8 bits, the last noise bits are discarded anyway.

  //ADCSRA = (ADCSRA & 0xF8) | 0x05;
}

void loop() {
  // If DISABLE_PIN is NOT connected to GND, zero out all masks to disable output
  if (digitalRead(DISABLE_PIN) == HIGH) {
    joy1_b_mask = 0;
    joy1_d_mask = 0;
    joy2_b_mask = 0;
    joy2_d_mask = 0;
    return; // Skip reading pot
  }

  int raw_reading = analogRead(A0);
  
#ifdef USE_10_BIT_MODE
  // Keep the full 10-bit ADC resolution (0-1023)
  uint16_t value_bits = raw_reading;
#else
  // Convert Arduino 10-bit ADC to 7 bits (0-127) by shifting 3 (1024 -> 128)
  uint16_t value_bits = raw_reading >> 3; 
#endif

  // --- Precalculate masks for the ISR ---

#ifdef USE_10_BIT_MODE
  // In 10-bit mode, bits 0-6 go to Joy 2 (COM2) exactly like 7-bit mode
  // The remaining bits 7, 8, 9 go to Joy 1 (COM1)
  // Let's map bit 7 -> Up (D8 = PORTB 0), bit 8 -> Down (D9 = PORTB 1), bit 9 -> Left (D10 = PORTB 2)
  joy1_b_mask = (value_bits >> 7) & 0x07; // Extract bits 7,8,9
  // Fire 1, 2, 3 on Joy 1 are unused and kept floating
  joy1_d_mask = 0;
#endif

  // Bits 0,1,2,3 go via direction pins D8-D11 (Register B)
  joy2_b_mask = (value_bits & 0x0F);

  // Bits 4,5,6 go via fire pins D4-D6 (Register D)
  joy2_d_mask = ((value_bits >> 4) & 0x07) << 4; 
}

#ifdef USE_10_BIT_MODE
// ISR for COM1 (Joystick 1)
void isr_com1() {  
  if ((PIND & _BV(PD2)) == 0) { 
    // COM1 at LOW -> CPC is reading Joystick 1.
    DDRB = (DDRB & 0xF0) | joy1_b_mask; 
    DDRD = (DDRD & 0x8F) | joy1_d_mask;
  } else {
    // Release pins because CPC finished reading Joystick 1
    DDRB &= 0xF0; 
    DDRD &= 0x8F; 
  }
}
#endif

// ISR for COM2 (Joystick 2) - handles bits 0-6 via D8-D11 and D4-D6
void isr_com2() {
  if ((PIND & _BV(PD3)) == 0) { 
    // COM2 at LOW -> CPC is reading Joystick 2.
    // We use Register B for bits 0-3 and Register D for bits 4-6
    DDRB = (DDRB & 0xF0) | joy2_b_mask; 
    DDRD = (DDRD & 0x8F) | joy2_d_mask;
  } else {
    // Release all pins because CPC finished reading Joystick 2
    DDRB &= 0xF0; 
    DDRD &= 0x8F; 
  }
}