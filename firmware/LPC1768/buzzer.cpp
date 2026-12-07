// =====================================================================
//  buzzer.cpp - Buzzer driver (enter / exit / warning sounds)
//  Team 4 - Occupancy Counter | Mbed OS 6 | LPC1768
//
//  HOW IT WORKS:
//  A sound is a list of notes (frequency + duration). The buzzer makes a
//  tone with PWM: period = 1 / frequency, 50% duty cycle. Silence = 0%.
//  buzzer_play() only sets a flag; a separate thread waits for the flag
//  and plays the notes, so the caller never waits.
//  Note: on the LPC1768 all PWM pins share one period. Only the buzzer
//  uses PWM in our project, so this is fine.
// =====================================================================
#include "buzzer.h"

struct Note {
    uint16_t freq;   // Hz, 0 = silence
    uint16_t ms;     // duration
};

struct Sound {
    Note notes[BUZZER_MAX_NOTES];
    int  count;
};

// ---- Default (preloaded) sounds ----
// Each sound: { {frequency Hz, duration ms}, ... }, number of notes
static Sound sounds[SOUND_COUNT] = {
    // ENTER: rising "beep-BEEP"
    { { {1000, 100}, {0, 40}, {1500, 150} }, 3 },
    // EXIT: falling "BEEP-beep"
    { { {1500, 100}, {0, 40}, {1000, 150} }, 3 },
    // WARNING: three short high beeps
    { { {2500, 150}, {0, 100}, {2500, 150}, {0, 100}, {2500, 150} }, 5 },
};

static PwmOut     buzzer(BUZZER_PIN);
static Mutex      soundLock;          // protects sounds[] (loaded from radio)
static EventFlags requests;           // bit 0 = ENTER, 1 = EXIT, 2 = WARNING
static Thread     buzzerThread(osPriorityNormal, 1024);

static void playSound(BuzzerSound s) {
    // Copy the sound first, so a new sound can be loaded while playing
    soundLock.lock();
    Sound copy = sounds[s];
    soundLock.unlock();

    for (int i = 0; i < copy.count; i++) {
        if (copy.notes[i].freq == 0) {
            buzzer.write(0.0f);                          // silence
        } else {
            buzzer.period_us(1000000 / copy.notes[i].freq);
            buzzer.write(0.5f);                          // 50% duty = tone
        }
        ThisThread::sleep_for(std::chrono::milliseconds(copy.notes[i].ms));
    }
    buzzer.write(0.0f);                                  // always end silent
}

static void buzzerTask(void) {
    while (true) {
        // Sleep until at least one sound is requested
        uint32_t f = requests.wait_any((1UL << SOUND_ENTER) |
                                       (1UL << SOUND_EXIT)  |
                                       (1UL << SOUND_WARNING));
        // The warning is the most important, so it plays first
        if (f & (1UL << SOUND_WARNING)) playSound(SOUND_WARNING);
        if (f & (1UL << SOUND_ENTER))   playSound(SOUND_ENTER);
        if (f & (1UL << SOUND_EXIT))    playSound(SOUND_EXIT);
    }
}

void buzzer_start(void) {
    buzzer.write(0.0f);
    buzzerThread.start(buzzerTask);
}

void buzzer_play(BuzzerSound sound) {
    // If the same sound is requested again before it starts, it plays once
    if (sound < 0 || sound >= SOUND_COUNT) return;
    requests.set(1UL << sound);
}

bool buzzer_load_sound(BuzzerSound sound, const uint8_t *data, int length) {
    if (sound < 0 || sound >= SOUND_COUNT || data == nullptr) return false;
    if (length < 4 || length > BUZZER_MAX_NOTES * 4 || length % 4 != 0) return false;

    // Check every note first; the old sound is replaced only if ALL notes
    // are valid, so damaged data can never break the buzzer.
    Sound s;
    s.count = length / 4;
    for (int i = 0; i < s.count; i++) {
        uint16_t freq = data[4 * i]     | (data[4 * i + 1] << 8);
        uint16_t ms   = data[4 * i + 2] | (data[4 * i + 3] << 8);
        if (freq != 0 && (freq < 100 || freq > 10000)) return false;
        if (ms < 1 || ms > 2000) return false;
        s.notes[i].freq = freq;
        s.notes[i].ms   = ms;
    }

    soundLock.lock();
    sounds[sound] = s;
    soundLock.unlock();
    return true;
}
