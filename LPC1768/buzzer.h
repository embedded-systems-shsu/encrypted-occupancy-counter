// =====================================================================
//  buzzer.h - Buzzer driver (enter / exit / warning sounds)
//  Team 4 - Occupancy Counter | Mbed OS 6 | LPC1768
// =====================================================================
#ifndef BUZZER_H
#define BUZZER_H

#include "mbed.h"

// ---- Pin ----
#define BUZZER_PIN        p25     // PWM pin (from main_for_LPC_board.cpp)

// ---- Limits ----
#define BUZZER_MAX_NOTES  16      // max notes in one sound

// Sounds the system can play
enum BuzzerSound {
    SOUND_ENTER   = 0,   // a person entered
    SOUND_EXIT    = 1,   // a person left
    SOUND_WARNING = 2,   // near-capacity warning (90%)
    SOUND_COUNT   = 3
};

// Start the buzzer thread. Call once at the start of main().
void buzzer_start(void);

// Play a sound. Returns immediately: the sound plays in the background,
// so counting and the radio are never blocked. Safe to call from an interrupt.
void buzzer_play(BuzzerSound sound);

// Replace a sound with new data received over the air (Task 5).
// Call it with the DECRYPTED data. Format: one note = 4 bytes,
//   bytes 0-1: frequency in Hz (little-endian, 0 = silence)
//   bytes 2-3: duration in ms  (little-endian)
// Valid: 1..16 notes, frequency 0 or 100..10000 Hz, duration 1..2000 ms.
// Returns false (and keeps the old sound) if the data is not valid.
bool buzzer_load_sound(BuzzerSound sound, const uint8_t *data, int length);

#endif // BUZZER_H
