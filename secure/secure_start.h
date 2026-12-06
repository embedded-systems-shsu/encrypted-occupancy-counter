#ifndef SECURE_START_H
#define SECURE_START_H

#include "mbed.h"
#include "auth.h"
#include <string.h>

inline int hexDigit(int c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

inline void readBootSeed(bool boardA) {
    uint8_t seed[24];
    printf("Paste 48 fresh random hex digits for this board, then Enter.\n");
    while (true) {
        int digits = 0;
        bool good = true;
        while (true) {
            int c = getchar();
            if (c < 0) { ThisThread::sleep_for(10ms); continue; }
            if (c == '\r' || c == '\n') break;
            int value = hexDigit(c);
            if (value < 0 || digits >= 48) { good = false; continue; }
            if (digits % 2 == 0) seed[digits / 2] = value << 4;
            else seed[digits / 2] |= value;
            digits++;
        }
        if (good && digits == 48) break;
        printf("Please enter exactly 48 hex digits.\n");
    }
    auth_init(boardA, seed);
    memset(seed, 0, sizeof(seed));
}

inline uint32_t elapsedMs(Timer &timer) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(timer.elapsed_time()).count();
}
#endif
