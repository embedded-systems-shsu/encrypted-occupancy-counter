#include "counter.h"
#include "packet.h"
#include <cassert>
#include <cstdio>

void testBeam() {
    Beam beam(false, 0);
    // Ignore short blockages, then count a steady blockage.
    assert(!beam.update(true, 10));
    assert(!beam.update(false, 15));
    assert(!beam.update(true, 20));
    assert(!beam.update(true, 219));
    assert(beam.update(true, 220));
    assert(!beam.update(true, 1000));

    // A short gap between blockages shouldn't count twice.
    assert(!beam.update(false, 1010));
    assert(!beam.update(true, 1110));
    assert(!beam.update(true, 1310));

    // Clear the beam for 200 ms and block it again.
    assert(!beam.update(false, 1400));
    assert(!beam.update(false, 1599));
    assert(!beam.update(false, 1600));
    assert(!beam.update(true, 1610));
    assert(!beam.update(true, 1809));
    assert(beam.update(true, 1810));

    Beam blockedAtBoot(true, 0);
    assert(!blockedAtBoot.update(true, 250));
    assert(!blockedAtBoot.update(false, 260));
    assert(!blockedAtBoot.update(false, 460));
    assert(!blockedAtBoot.update(true, 470));
    assert(blockedAtBoot.update(true, 670));
    puts("Beam tests passed");
}

void testCounter() {
    Counter c;
    assert(c.occupancy == 0);
    c.enter();
    c.enter();
    c.enter();
    assert(c.occupancy == 3);
    assert(c.receiveExits(1) == 1);
    assert(c.occupancy == 2);
    assert(c.receiveExits(1) == 0);
    assert(c.receiveExits(0) == 0);
    assert(c.occupancy == 2);
    assert(c.receiveExits(3) == 2);
    assert(c.occupancy == 0);
    assert(c.receiveExits(4) == 1);
    assert(c.occupancy == 0);
    c.enter();
    assert(c.occupancy == 1);
    puts("Counter tests passed");
}

void testCapacity() {
    Counter c;
    for (int i = 0; i < MAX_OCCUPANCY + 1; i++) c.enter();
    assert(c.occupancy == MAX_OCCUPANCY);
    c.receiveExits(1);
    assert(c.occupancy == MAX_OCCUPANCY);
    c.receiveExits(2);
    assert(c.occupancy == MAX_OCCUPANCY - 1);
    puts("Capacity test passed");
}

int main() {
    testBeam();
    testCounter();
    testCapacity();
    assert(sizeof(Packet) == 24);
    puts("Packet size test passed");
}
