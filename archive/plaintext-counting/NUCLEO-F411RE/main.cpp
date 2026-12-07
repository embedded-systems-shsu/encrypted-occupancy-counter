#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"

DigitalIn optoSensor(D15);
nRF24L01P my_nrf24l01p(D11, D12, D13, D2, D4, D7);

int main() {
    setupRadio(my_nrf24l01p);
    Timer timer;
    timer.start();
    Beam beam(optoSensor == 0, 0);
    uint32_t exitTotal = 0;
    uint32_t lastSend = 0;
    int lastOccupancy = -1;
    uint32_t lastEntryTotal = 0;
    printf("Board B ready (plaintext test)\n");

    while (true) {
        uint32_t now = std::chrono::duration_cast<std::chrono::milliseconds>(timer.elapsed_time()).count();
        if (beam.update(optoSensor == 0, now)) {
            exitTotal++;
            printf("Exit total: %lu\n", (unsigned long)exitTotal);
        }

        if (now - lastSend >= 200) {
            Packet packet = {EXIT_PACKET, now, exitTotal, 0, 0, 0};
            sendPacket(my_nrf24l01p, packet);
            lastSend = now;
        }

        Packet packet;
        if (receivePacket(my_nrf24l01p, packet) && packet.type == STATUS_PACKET) {
            if ((int)packet.occupancy != lastOccupancy || packet.entryTotal != lastEntryTotal) {
                lastOccupancy = packet.occupancy;
                lastEntryTotal = packet.entryTotal;
                printf("Entry total: %lu. Occupancy from A: %d\n", (unsigned long)lastEntryTotal, lastOccupancy);
            }
        }
        ThisThread::sleep_for(2ms);
    }
}
