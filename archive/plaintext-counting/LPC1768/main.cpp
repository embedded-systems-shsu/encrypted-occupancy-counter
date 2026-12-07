#include "mbed.h"
#include "radio_setup.h"
#include "counter.h"
#include "display.h"
#include "buzzer.h"

DigitalIn optoSensor(p11);
nRF24L01P my_nrf24l01p(p5, p6, p7, p8, p9, p10);

int main() {
    setupRadio(my_nrf24l01p);
    buzzer_start();
    display_start();
    display_set_capacity(MAX_OCCUPANCY);
    display_set_occupancy(0);
    Timer timer;
    timer.start();
    Beam beam(optoSensor == 1, 0);
    Counter counter;
    printf("Board A ready (plaintext test)\n");

    while (true) {
        uint32_t now = std::chrono::duration_cast<std::chrono::milliseconds>(timer.elapsed_time()).count();
        if (beam.update(optoSensor == 1, now)) {
            counter.enter();
            buzzer_play(SOUND_ENTER);
            if (display_set_occupancy(counter.occupancy)) buzzer_play(SOUND_WARNING);
            printf("Entry. Occupancy: %d\n", counter.occupancy);
        }

        Packet packet;
        if (receivePacket(my_nrf24l01p, packet) && packet.type == EXIT_PACKET) {
            if (counter.receiveExits(packet.exitTotal)) {
                buzzer_play(SOUND_EXIT);
                if (display_set_occupancy(counter.occupancy)) buzzer_play(SOUND_WARNING);
                printf("Exit total: %lu. Occupancy: %d\n", (unsigned long)packet.exitTotal, counter.occupancy);
            }
            Packet status = {STATUS_PACKET, now, counter.lastExitTotal, (uint32_t)counter.occupancy, (uint32_t)counter.entries, 0};
            sendPacket(my_nrf24l01p, status);
        }

        ThisThread::sleep_for(2ms);
    }
}
