#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"
#include "secure_start.h"

DigitalIn optoSensor(D15);
nRF24L01P my_nrf24l01p(D11, D12, D13, D2, D4, D7);
Timer timer;
uint32_t exitTotal = 0;
Mutex countLock;
Thread sensorThread(osPriorityNormal, 2048);

void countExits() {
    Beam beam(optoSensor == 0, elapsedMs(timer));
    while (true) {
        if (beam.update(optoSensor == 0, elapsedMs(timer))) {
            countLock.lock();
            exitTotal++;
            printf("Exit total: %lu\n", (unsigned long)exitTotal);
            countLock.unlock();
        }
        ThisThread::sleep_for(2ms);
    }
}

int main() {
    setupRadio(my_nrf24l01p);
    readBootSeed(false);
    timer.start();
    sensorThread.start(countExits);
    int lastOccupancy = -1;
    uint32_t lastEntryTotal = 0;

    while (true) {
        if (!sessionReady()) {
            if (!startVerify() || !start_keys()) {
                clear();
                ThisThread::sleep_for(200ms);
                continue;
            }
            printf("Authentication and key exchange complete\n");
        }
        countLock.lock();
        Packet packet = {EXIT_PACKET, elapsedMs(timer), exitTotal, 0, 0, 0};
        countLock.unlock();
        Packet status;
        if (!sendData((uint8_t *)&packet, sizeof(packet)) ||
            !receiveData((uint8_t *)&status, sizeof(status)) || status.type != STATUS_PACKET) {
            clear();
            printf("Secure connection lost. Retrying.\n");
            continue;
        }
        if ((int)status.occupancy != lastOccupancy || status.entryTotal != lastEntryTotal) {
            lastOccupancy = status.occupancy;
            lastEntryTotal = status.entryTotal;
            printf("Entry total: %lu. Occupancy from A: %d\n", (unsigned long)lastEntryTotal, lastOccupancy);
        }
        ThisThread::sleep_for(200ms);
    }
}
