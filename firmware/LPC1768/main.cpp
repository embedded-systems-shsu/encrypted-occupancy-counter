#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"
#include "display.h"
#include "buzzer.h"
#include "secure_start.h"
#include "audio_task5.h"
#include "auth_wire.h"

// Board A supplies Kr to Board B during key exchange.
const uint8_t Kr[16] = {
    0x12, 0x34, 0x56, 0x78, 0x90, 0xab, 0xcd, 0xef,
    0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88
};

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

bool loadSound(uint8_t sound, const uint8_t *data, int length) {
    return buzzer_load_sound((BuzzerSound)sound, data, length);
}

bool receiveSound() {
    audio_t5_reset_receiver();
    Timer timeout;
    timeout.start();
    uint8_t result = 0;
    while (timeout.elapsed_time() < std::chrono::seconds(3)) {
        uint8_t packet[24];
        if (radioReceive24(packet, 20) && audio_t5_receive_packet(packet, 24)) {
            result = 1;
            break;
        }
    }
    audio_t5_reset_receiver();
    printf(result ? "New sound loaded\n" : "Sound update rejected or incomplete\n");
    return sendData(&result, 1);
}

int main() {
    setupRadio(my_nrf24l01p);
    buzzer_start();
    display_start();
    display_set_capacity(MAX_OCCUPANCY);
    display_set_occupancy(0);
    audio_t5_init(auth_encrypt_audio, auth_decrypt_audio, radioSend24, loadSound);
    auth_init(true, readBootNumber());
    timer.start();
    sensorThread.start(countEntries);
    printf("Board A waiting for authentication\n");

    while (true) {
        if (!sessionReady()) {
            if (!respondVerify() || !respond_keys(Kr)) {
                clear();
                continue;
            }
            audio_t5_new_session();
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
        if (!sendData((uint8_t *)&status, sizeof(status)) ||
            (packet.reserved == 1 && !receiveSound())) {
            clear();
            printf("Secure connection lost. Retrying.\n");
        }
    }
}
