#include "counter.h"
#include "packet.h"
#include <cassert>
#include <cstdio>

void testBeam() {
    Beam beam(false, 0);
    // Brief interruptions, then a steady blockage.
    assert(!beam.update(true, 10));
    assert(!beam.update(false, 15));
    assert(!beam.update(true, 20));
    assert(!beam.update(true, 39));
    assert(beam.update(true, 40));
    assert(!beam.update(true, 1000));

    // Clear the beam and block it again.
    assert(!beam.update(false, 1010));
    assert(!beam.update(false, 1030));
    assert(!beam.update(true, 1040));
    assert(beam.update(true, 1060));

    Beam blockedAtBoot(true, 0);
    assert(!blockedAtBoot.update(true, 50));
    assert(!blockedAtBoot.update(false, 60));
    assert(!blockedAtBoot.update(false, 80));
    assert(!blockedAtBoot.update(true, 90));
    assert(blockedAtBoot.update(true, 110));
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
