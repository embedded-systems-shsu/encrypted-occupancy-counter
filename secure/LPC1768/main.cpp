#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"
#include "display.h"
#include "buzzer.h"
#include "secure_start.h"

DigitalIn optoSensor(p11);
nRF24L01P my_nrf24l01p(p5, p6, p7, p8, p9, p10);
Timer timer;
Counter counter;
Mutex countLock;
Thread sensorThread(osPriorityNormal, 2048);

void countEntries() {
    Beam beam(optoSensor == 1, elapsedMs(timer));
    while (true) {
        if (beam.update(optoSensor == 1, elapsedMs(timer))) {
            countLock.lock();
            counter.enter();
            buzzer_play(SOUND_ENTER);
            if (display_set_occupancy(counter.occupancy)) buzzer_play(SOUND_WARNING);
            printf("Entry. Occupancy: %d\n", counter.occupancy);
            countLock.unlock();
        }
        ThisThread::sleep_for(2ms);
    }
}

int main() {
    setupRadio(my_nrf24l01p);
    buzzer_start();
    display_start();
    display_set_capacity(MAX_OCCUPANCY);
    display_set_occupancy(0);
    readBootSeed(true);
    timer.start();
    sensorThread.start(countEntries);
    printf("Board A waiting for authentication\n");

    while (true) {
        if (!sessionReady()) {
            if (!respondVerify() || !respond_keys()) {
                clear();
                continue;
            }
            printf("Authentication and key exchange complete\n");
        }
        Packet packet;
        if (!receiveData((uint8_t *)&packet, sizeof(packet)) || packet.type != EXIT_PACKET) {
            clear();
            printf("Secure connection lost. Retrying.\n");
            continue;
        }
        countLock.lock();
        if (counter.receiveExits(packet.exitTotal)) {
            buzzer_play(SOUND_EXIT);
            if (display_set_occupancy(counter.occupancy)) buzzer_play(SOUND_WARNING);
            printf("Exit total: %lu. Occupancy: %d\n", (unsigned long)packet.exitTotal, counter.occupancy);
        }
        Packet status = {STATUS_PACKET, elapsedMs(timer), counter.lastExitTotal,
                         (uint32_t)counter.occupancy, (uint32_t)counter.entries, 0};
        countLock.unlock();
        if (!sendData((uint8_t *)&status, sizeof(status))) {
            clear();
            printf("Secure connection lost. Retrying.\n");
        }
    }
}
