# Plaintext counting firmware

This is the basic counting system we used before integrating authenticated encryption. We kept both original mains for hardware troubleshooting and to document the earlier stage of the project.

To build this version in Mbed Studio:

1. Copy `nRF24L01P.cpp`, `nRF24L01P.h`, `counter.h`, `packet.h` and `radio_setup.h` from [firmware/Shared/](../../firmware/Shared/) into the Mbed project application folder.
2. For Board A, copy `main.cpp` from [LPC1768/](LPC1768/) and the four display and buzzer files (`display.cpp`, `display.h`, `buzzer.cpp`, `buzzer.h`) from [firmware/LPC1768/](../../firmware/LPC1768/). Select the `LPC1768` target.
3. For Board B, copy `main.cpp` from [NUCLEO-F411RE/](NUCLEO-F411RE/) and select the `NUCLEO_F411RE` target. Remove the LPC display and buzzer files if reusing the same Mbed project.
4. Keep only the appropriate application files and one `main.cpp`. Build and flash both boards with the plaintext versions. Open their serial terminals and test entries and exits.

The plaintext version does not use boot numbers or encrypted sound updates. Use both final encrypted mains from [firmware/](../../firmware/) to demonstrate the finished project. See [BUILD-AND-RUN.md](../../documentation/BUILD-AND-RUN.md).
