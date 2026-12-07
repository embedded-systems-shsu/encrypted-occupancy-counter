// =====================================================================
//  display.cpp - 4-digit 7-segment display driver (5642AS)
//  Team 4 - Occupancy Counter | Mbed OS 6 | LPC1768
//
//  HOW IT WORKS (multiplexing):
//  The 4 digits share the same 8 segment pins, so only ONE digit can be
//  on at a time. A separate thread turns on digit 1, then 2, 3, 4, and
//  starts again, every 2 ms. This is so fast that the eye sees all four
//  digits at the same time.
// =====================================================================
#include "display.h"

// ---- Pins ----
static BusOut segments(SEG_PINS);   // bit0 = A ... bit7 = DP
static BusOut digits(DIG_PINS);     // bit0 = digit 1 (left) ... bit3 = digit 4

// ---- Polarity (set in display.h) ----
#if SEGMENT_ACTIVE_HIGH
    #define SEG_OUT(x)    ((x) & 0xFF)
#else
    #define SEG_OUT(x)    ((~(x)) & 0xFF)
#endif

#if DIGIT_ACTIVE_HIGH
    #define DIGITS_OFF    0x00
    #define DIGIT_ON(i)   (1 << (i))
#else
    #define DIGITS_OFF    0x0F
    #define DIGIT_ON(i)   (0x0F & ~(1 << (i)))
#endif

// ---- Segment patterns (bit0=A, bit1=B, ... bit6=G, bit7=DP) ----
//      AAA
//     F   B
//      GGG
//     E   C
//      DDD  DP
static const uint8_t DIGIT_SEGS[10] = {
    0x3F, // 0
    0x06, // 1
    0x5B, // 2
    0x4F, // 3
    0x66, // 4
    0x6D, // 5
    0x7D, // 6
    0x07, // 7
    0x7F, // 8
    0x6F  // 9
};
#define SEG_F      0x71
#define SEG_U      0x3E
#define SEG_L      0x38
#define SEG_DASH   0x40   // only segment G
#define SEG_BLANK  0x00

// ---- Display state (shared between threads -> protected by a Mutex) ----
enum DisplayMode { DISPLAY_NORMAL, DISPLAY_WARNING, DISPLAY_FULL };

static Mutex       stateLock;
static int         occupancy     = 0;
static int         capacity      = DISPLAY_DEFAULT_CAPACITY;
static DisplayMode mode          = DISPLAY_NORMAL;
static int         lastDirection = +1;      // +1 = entering, -1 = leaving
static Kernel::Clock::time_point lastActivity; // time of the last count change
static bool        rawMode       = false;
static uint8_t     rawSegs[4]    = {0, 0, 0, 0};

// Above-normal priority so the refresh stays smooth (no flicker)
static Thread refreshThread(osPriorityAboveNormal, 1024);

// ---------------------------------------------------------------------
//  Frame building: decide the 4 segment patterns to show right now
// ---------------------------------------------------------------------
static void numberFrame(int n, uint8_t f[4]) {
    // Right-aligned, no leading zeros: 105 -> " 105"
    for (int i = 3; i >= 0; i--) {
        if (i == 3 || n > 0) {
            f[i] = DIGIT_SEGS[n % 10];
            n /= 10;
        } else {
            f[i] = SEG_BLANK;
        }
    }
}

static void arrowFrame(int direction, int step, uint8_t f[4]) {
    // A dash "snake" that moves across the display in the direction of
    // the last movement:  -   ,--  ,--- ,----, ---,  --,   -,    (enter)
    static const uint8_t MASKS[8] = {
        0x1, 0x3, 0x7, 0xF, 0xE, 0xC, 0x8, 0x0
    };
    uint8_t mask = MASKS[step % 8];
    for (int i = 0; i < 4; i++) {
        int pos = (direction > 0) ? i : (3 - i);   // mirror for leaving
        f[pos] = (mask & (1 << i)) ? SEG_DASH : SEG_BLANK;
    }
}

static void buildFrame(uint8_t f[4]) {
    // Copy the shared state quickly, then release the lock
    stateLock.lock();
    int  n      = occupancy;
    int  m      = mode;
    int  dir    = lastDirection;
    bool raw    = rawMode;
    auto last   = lastActivity;
    uint8_t r[4] = {rawSegs[0], rawSegs[1], rawSegs[2], rawSegs[3]};
    stateLock.unlock();

    auto now = Kernel::Clock::now();

    if (raw) {
        for (int i = 0; i < 4; i++) f[i] = r[i];
        return;
    }

    switch (m) {
        case DISPLAY_FULL:
            f[0] = SEG_F; f[1] = SEG_U; f[2] = SEG_L; f[3] = SEG_L;
            break;

        case DISPLAY_WARNING: {
            // Blink: 500 ms on, 500 ms off
            bool on = ((now.time_since_epoch() / 500ms) % 2) == 0;
            if (on) numberFrame(n, f);
            else    f[0] = f[1] = f[2] = f[3] = SEG_BLANK;
            break;
        }

        default: // DISPLAY_NORMAL
            if (now - last > DISPLAY_IDLE_TIMEOUT) {
                int step = (now.time_since_epoch() / 150ms) % 8;
                arrowFrame(dir, step, f);
            } else {
                numberFrame(n, f);
            }
            break;
    }
}

// ---------------------------------------------------------------------
//  Refresh thread: multiplexing
// ---------------------------------------------------------------------
static void refreshTask(void) {
    uint8_t frame[4];
    int d = 0;

    while (true) {
        if (d == 0) {
            buildFrame(frame);        // new frame once per full cycle
        }
        digits   = DIGITS_OFF;        // 1) all digits off (avoids "ghosting")
        segments = SEG_OUT(frame[d]); // 2) put this digit's pattern on the segments
        digits   = DIGIT_ON(d);       // 3) turn on only this digit
        ThisThread::sleep_for(2ms);   // 4) keep it on for 2 ms
        d = (d + 1) % 4;              // 5) next digit
    }
}

// ---------------------------------------------------------------------
//  Public functions
// ---------------------------------------------------------------------
void display_start(void) {
    digits   = DIGITS_OFF;
    segments = SEG_OUT(SEG_BLANK);
    stateLock.lock();
    lastActivity = Kernel::Clock::now();
    stateLock.unlock();
    refreshThread.start(refreshTask);
}

void display_set_capacity(int cap) {
    if (cap < 1)    cap = 1;
    if (cap > 9999) cap = 9999;
    stateLock.lock();
    capacity = cap;
    stateLock.unlock();
    display_set_occupancy(occupancy);   // re-check the state
}

bool display_set_occupancy(int n) {
    if (n < 0)    n = 0;
    if (n > 9999) n = 9999;

    stateLock.lock();

    if (n != occupancy) {
        lastDirection = (n > occupancy) ? +1 : -1;
        lastActivity  = Kernel::Clock::now();
    }
    occupancy = n;

    int warnOn  = capacity * 90 / 100;   // warning starts at 90%
    int warnOff = capacity * 85 / 100;   // warning stops below 85% (hysteresis)

    DisplayMode old = mode;

    // State machine: FULL has priority; WARNING turns on at 90% and only
    // turns off below 85%, so the display does not flicker around 90%.

    if (n >= capacity) {
        mode = DISPLAY_FULL;
    } else if (mode == DISPLAY_FULL) {
        mode = (n >= warnOff) ? DISPLAY_WARNING : DISPLAY_NORMAL;
    } else if (mode == DISPLAY_NORMAL && n >= warnOn) {
        mode = DISPLAY_WARNING;
    } else if (mode == DISPLAY_WARNING && n < warnOff) {
        mode = DISPLAY_NORMAL;
    }

    bool warningStarted = (old == DISPLAY_NORMAL && mode == DISPLAY_WARNING);

    stateLock.unlock();
    return warningStarted;
}

void display_raw(uint8_t d1, uint8_t d2, uint8_t d3, uint8_t d4) {
    stateLock.lock();
    rawSegs[0] = d1; rawSegs[1] = d2; rawSegs[2] = d3; rawSegs[3] = d4;
    rawMode = true;
    stateLock.unlock();
}

void display_raw_off(void) {
    stateLock.lock();
    rawMode = false;
    stateLock.unlock();
}
