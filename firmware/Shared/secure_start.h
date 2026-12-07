#ifndef SECURE_START_H
#define SECURE_START_H

#include "mbed.h"
#include "auth.h"

// Enter a new positive boot number each time this board starts.
inline uint32_t readBootNumber() {
    printf("Enter a new boot number, then press Enter.\n");
    while (true) {
        uint32_t number = 0;
        bool good = true;
        while (true) {
            int c = getchar();
            if (c < 0) { ThisThread::sleep_for(10ms); continue; }
            if (c == '\r' || c == '\n') break;
            if (c < '0' || c > '9') { good = false; continue; }
            if (number > (0xffffffffUL - (c - '0')) / 10) {
                good = false;
                continue;
            }
            number = number * 10 + (c - '0');
        }
        if (good && number > 0) return number;
        printf("Please enter a positive number from 1 to 4294967295.\n");
    }
}

inline uint32_t elapsedMs(Timer &timer) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(timer.elapsed_time()).count();
}
#endif
