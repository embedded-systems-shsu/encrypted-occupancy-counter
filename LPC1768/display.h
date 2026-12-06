// =====================================================================
//  display.h - 4-digit 7-segment display driver (5642AS)
//  Team 4 - Occupancy Counter | Mbed OS 6 | LPC1768
// =====================================================================
#ifndef DISPLAY_H
#define DISPLAY_H

#include "mbed.h"

// ---- Pins ----
//                A    B    C    D    E    F    G    DP
#define SEG_PINS p13, p14, p15, p16, p17, p18, p19, p20
//               digit 1 (left) ... digit 4 (right)
#define DIG_PINS p21, p22, p23, p24

// ---- Polarity ----
// 5642AS is common cathode ("A") -> segment pin HIGH = segment on.
// Digit pins drive NPN transistors -> digit pin HIGH = digit on.
// Both confirmed by the hardware test in main_for_LPC_board.cpp.
#define SEGMENT_ACTIVE_HIGH   1
#define DIGIT_ACTIVE_HIGH     1

// ---- Behaviour ----
#define DISPLAY_DEFAULT_CAPACITY 9999   // "FULL" value (spec: 9999)
#define DISPLAY_IDLE_TIMEOUT     10s    // no change this long -> arrows

// ---------------------------------------------------------------------
//  PUBLIC FUNCTIONS
// ---------------------------------------------------------------------

// Start the display refresh thread. Call once at the start of main().
void display_start(void);

// Set the maximum capacity (the value where "FULL" is shown).
void display_set_capacity(int capacity);

// Give the display the current occupancy (number of people inside).
// The display decides by itself what to show:
//   - FULL     : occupancy >= capacity            -> "FULL"
//   - WARNING  : occupancy >= 90% of capacity     -> blinking number
//                (turns off only below 85%: hysteresis)
//   - NORMAL   : number; after DISPLAY_IDLE_TIMEOUT without change,
//                arrows show the direction of the last movement
// Returns true ONLY at the moment the warning starts,
// so the caller can play the warning sound once.
// Do NOT call it from an interrupt (it uses a Mutex); call it from the
// main loop or a thread.
bool display_set_occupancy(int occupancy);

// For testing: show raw segment patterns (bit0=A ... bit6=G, bit7=DP)
// for digits 1..4. display_raw_off() goes back to normal mode.
void display_raw(uint8_t d1, uint8_t d2, uint8_t d3, uint8_t d4);
void display_raw_off(void);

#endif // DISPLAY_H
