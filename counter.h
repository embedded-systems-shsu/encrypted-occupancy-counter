#ifndef COUNTER_H
#define COUNTER_H

#include <stdint.h>

#ifndef OCCUPANCY_CAPACITY
#define OCCUPANCY_CAPACITY 9999
#endif
const int MAX_OCCUPANCY = OCCUPANCY_CAPACITY;

class Beam {
    bool stable, previous;
    uint32_t changed;
public:
    Beam(bool blocked, uint32_t now) : stable(blocked), previous(blocked), changed(now) {}

    bool update(bool blocked, uint32_t now) {
        if (blocked != previous) {
            previous = blocked;
            changed = now;
        }
        if (blocked != stable && now - changed >= 200) {
            stable = blocked;
            return stable;
        }
        return false;
    }
};

class Counter {
public:
    int64_t entries = 0;
    int64_t exits = 0;
    uint32_t lastExitTotal = 0;
    int occupancy = 0;

    void updateOccupancy() {
        int64_t total = entries + exits;
        if (total > MAX_OCCUPANCY) total = MAX_OCCUPANCY;
        occupancy = total;
    }

    void enter() {
        entries++;
        updateOccupancy();
    }

    uint32_t receiveExits(uint32_t total) {
        if (total <= lastExitTotal) return 0;
        uint32_t count = total - lastExitTotal;
        lastExitTotal = total;
        // Don't let exits bring the count below zero.
        int64_t inside = entries + exits;
        if (count > inside) exits -= inside;
        else exits -= count;
        updateOccupancy();
        return count;
    }
};

#endif
