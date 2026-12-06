# Report info - some notes Esra and Tyler can use for the report

Plz generally follow Dr. Rasheed's template on Blackboard and keep using our existing report. Once we get to a working demo, plz double check everything matches what we ended up using/doing.

## Board setup

Our original plan was to use two LPC1768 boards. Board A worked, but the original Board B had timing and serial communication issues. Its interface firmware version was 16457, compared to 221130 on Board A, and its sleep timing was about ten times longer than expected. Dr. Rasheed gave us an STM32 Nucleo-F411RE to replace Board B. We moved JP5 to U5V for USB power and updated its interface firmware. The LED and serial tests then worked. We used Mbed Studio with Mbed OS 6.17.0 and printf for serial output.

## Hardware

Board A (LPC1768) handles entries, the display and buzzer. Board B (Nucleo-F411RE) handles exits. Our wiring uses these pins:

| Connection | LPC1768 | Nucleo-F411RE |
|---|---|---|
| Radio MOSI | p5 | D11 |
| Radio MISO | p6 | D12 |
| Radio SCK | p7 | D13 |
| Radio CSN | p8 | D2 |
| Radio CE | p9 | D4 |
| Radio IRQ | p10 | D7 |
| Sensor output | p11 | D15 |
| Display segments A-G and DP | p13-p20 | |
| Digit select | p21-p24 | |
| Buzzer | p25 | |

The LPC sensor reads 1 when blocked, and the Nucleo sensor reads 0 when blocked. The 5642AS display is common cathode. We use eight 330-ohm segment resistors and four NPN transistors with 1-kilohm base resistors for digit selection. We only have one display and buzzer, both on Board A. Erik will make the circuit diagram with the remaining wiring details.

Our nRF24L01+ radios use Owen Edwards' driver, address 0x1F22676D90, -6 dBm output power, a 2000 kbps data rate and 24-byte packets for the basic counting code.

## Basic counting code

The software waits for a beam to be blocked for 20 ms before counting someone. The beam has to clear for 20 ms before another blockage can count. This helps with brief changes in the sensor signal and prevents counting someone multiple times if they stay in the beam.

Board A adds to its entry count. Board B sends its running exit total every 200 ms along with its timestamp (milliseconds since startup). Board A compares that total with the last one it received to calculate how many new exits occurred. Sending the total helps recover from missed packets and prevents duplicate packets from subtracting twice. Board A adds the positive entry count and negative exit count, ignores exits beyond the current occupancy, and sends its entry total and displayed occupancy back to Board B. Counts are kept in RAM. Both boards are reset together to start a new session.

Esra wrote the display and buzzer drivers. The display updates one digit at a time in a separate thread, shows FULL at the configured capacity, blinks near capacity and shows moving dashes in the last direction after more than 10 seconds without a count change in normal mode. The buzzer plays different sounds for entering, exiting and the capacity warning. Sound playback also runs in a separate thread. New sound data uses 4 bytes per note (2 for frequency in Hz and 2 for duration in ms, little-endian).

The display is limited to 9999, but the internal occupancy can keep increasing. With separate entry and exit sensors, we can't reliably tell if someone reverses direction at the same sensor. Missed radio messages can also cause count ordering problems when entries and exits occur during a disconnection.

## Security and audio

Hudson wrote the authentication, data exchange and key exchange code in AuthTest/. Erik and Tyler are working on the AE engine. Samuel wrote the audio transfer code. Esra reported that she tested it with dummy encryption: a 16-note sound was sent in six fragments, reassembled and loaded. Out-of-order and duplicate fragments were handled, and a changed ciphertext was rejected in that test. The basic counting code currently sends plaintext packets.

## Experimental results and user's manual

The November 28 repo mains were used for the original hardware tests. The new counting logic also has a small computer test in tests/counter_test.cpp.
