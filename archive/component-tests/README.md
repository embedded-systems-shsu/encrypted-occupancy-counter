# Original component tests

These are the original standalone programs we used to test the radios, sensors, display and buzzer before integrating the counting system.

To revisit these tests in Mbed Studio, copy the appropriate board's `.cpp` file from this folder into the application folder as `main.cpp`. Add `nRF24L01P.cpp` and `nRF24L01P.h` from [firmware/Shared/](../../firmware/Shared/). Select the matching target and build and flash. Keep only those three application files, plus the existing Mbed OS library and configuration.

The LPC test controls the display and buzzer directly. It uses different display code from the final project. These programs are kept as they were during development.
