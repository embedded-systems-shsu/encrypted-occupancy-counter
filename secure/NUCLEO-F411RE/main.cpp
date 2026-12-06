#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"
#include "secure_start.h"
#include "audio_task5.h"
#include "auth_wire.h"

DigitalIn optoSensor(D15);
DigitalIn soundButton(PC_13, PullUp);
nRF24L01P my_nrf24l01p(D11, D12, D13, D2, D4, D7);
Timer timer;
uint32_t exitTotal = 0;
bool soundRequested = false;
Mutex countLock;
Thread sensorThread(osPriorityNormal, 2048);

void countExits() {
    Beam beam(optoSensor == 0, elapsedMs(timer));
    Beam button(soundButton == 0, elapsedMs(timer));
    while (true) {
        if (beam.update(optoSensor == 0, elapsedMs(timer))) {
            countLock.lock();
            exitTotal++;
            printf("Exit total: %lu\n", (unsigned long)exitTotal);
            countLock.unlock();
        }
        if (button.update(soundButton == 0, elapsedMs(timer))) {
            countLock.lock();
            soundRequested = true;
            countLock.unlock();
        }
        ThisThread::sleep_for(2ms);
    }
}

bool sendSound(uint8_t sound) {
    // Two notes per sound: frequency in Hz, duration in ms.
    const uint16_t notes[3][4] = {
        {500, 200, 1800, 300},   // Entry
        {1800, 200, 500, 300},   // Exit
        {1200, 200, 2200, 300}   // Warning
    };
    uint8_t data[8];
    for (int i = 0; i < 4; i++) {
        data[i * 2] = notes[sound][i] & 255;
        data[i * 2 + 1] = notes[sound][i] >> 8;
    }
    return audio_t5_send_sound(sound, data, sizeof(data));
}

int main() {
    setupRadio(my_nrf24l01p);
    audio_t5_init(auth_encrypt_audio, auth_decrypt_audio, radioSend24, nullptr);
    auth_init(false, readBootNumber());
    timer.start();
    sensorThread.start(countExits);
    int lastOccupancy = -1;
    uint32_t lastEntryTotal = 0;
    uint8_t nextSound = 0;
    printf("Hold the blue button for half a second to change the entry sound.\n");

    while (true) {
        if (!sessionReady()) {
            if (!startVerify() || !start_keys()) {
                clear();
                ThisThread::sleep_for(200ms);
                continue;
            }
            audio_t5_new_session();
            printf("Authentication and key exchange complete\n");
        }
        countLock.lock();
        Packet packet = {EXIT_PACKET, elapsedMs(timer), exitTotal, 0, 0, 0};
        bool updateSound = soundRequested;
        soundRequested = false;
        countLock.unlock();
        if (updateSound) packet.reserved = 1;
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
        if (updateSound) {
            uint8_t result = 0;
            if (!sendSound(nextSound) || !receiveData(&result, 1)) {
                clear();
                printf("Sound update failed. Press the button to try again.\n");
            } else if (result == 1) {
                printf("Sound %d updated\n", nextSound + 1);
                nextSound = (nextSound + 1) % 3;
                printf("Next sound to change: %d (1 entry, 2 exit, 3 warning)\n", nextSound + 1);
            } else {
                printf("Sound update rejected. Press the button to try again.\n");
            }
        }
        ThisThread::sleep_for(200ms);
    }
}
