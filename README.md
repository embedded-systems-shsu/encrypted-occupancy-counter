# Encrypted Occupancy Counter (Video demo below)

**Sam Houston State University (SHSU)**  
**COSC 4347: Embedded System Design and IoT**

For our group project, we built an occupancy counter using two microcontrollers, photoelectric sensors, wireless communication and authenticated encryption. The system keeps track of people entering and leaving a room, shows the occupancy on a four-digit seven-segment display, and plays sounds for entries, exits and capacity warnings.

**[View photos and videos - full media gallery](documentation/MEDIA.md)**

## Project demo

The full 3-minute demo shows authentication and key exchange, entry and exit counting, automatic reconnection, capacity warnings, idle animations and encrypted wireless sound updates. Turn on the sound to hear the buzzer! We temporarily set the maximum occupancy to 10 for the demo.

https://github.com/user-attachments/assets/3a3e9392-5438-4bb0-9c72-8f9c8e0f1369

| Entry counting | Near-capacity warning and FULL |
| :---: | :---: |
| ![Entry counting](assets/entry-counting.gif) | ![Capacity warning and FULL](assets/capacity-warning-full.gif) |

## Our setup

| Board A - LPC1768 | Board B - NUCLEO-F411RE |
| :---: | :---: |
| [![Board A with its display, buzzer and entry sensors](assets/board-a-lpc1768.jpg)](assets/board-a-lpc1768.jpg) | [![Board B with its radio and exit sensor](assets/board-b-nucleo-f411re.jpg)](assets/board-b-nucleo-f411re.jpg) |
| Detects entries, calculates occupancy, drives the display and plays sounds. | Detects exits and sends counts and sound updates to Board A. |

## Features

- Entry and exit detection with a 200 ms debounce time.
- Occupancy counting with underflow protection and cumulative exit totals to help recover missed messages.
- Four-digit display with a normal capacity of 9999, blinking near-capacity warning, `FULL` at capacity and directional idle animations.
- Bidirectional wireless communication using nRF24L01+ radios, with authentication, key exchange and encrypted data exchanges.
- An authenticated encryption (AE) engine implemented in C++ using Dr. Rasheed's algorithm (128-bit key and state, 96-bit nonce, 64-bit tag).
- Different entry, exit and warning sounds, with encrypted wireless replacement sounds triggered by the blue user button on Board B.
- Automatic reauthentication when secure communication is interrupted.

## Hardware and software

| Part or tool | What we're using it for |
| --- | --- |
| NXP LPC1768 Mbed board (Board A) | Entry detection, occupancy, display and buzzer |
| STM32 Nucleo-F411RE (Board B) | Exit detection and sound updates |
| Two nRF24L01+ radios | 2.4 GHz wireless communication |
| Photoelectric sensors | Split entry sensor and combined exit sensor |
| 5642AS common-cathode seven-segment display | Four-digit occupancy display |
| Buzzer | Entry, exit and warning sounds |
| Resistors, NPN transistors and 3.3 V regulator | Display switching and sensor signal conditioning |
| Mbed Studio with Mbed OS 6.17.0 | Building and flashing the C++ firmware |
| Tera Term | Serial output and boot number input |

[Labeled picture of our hardware components](documentation/MEDIA.md#project-components)

### Circuit diagram

![Circuit diagram for both boards](documentation/circuit-diagram.png)

[View full-size diagram](documentation/circuit-diagram.png) | [Editable draw.io file](documentation/circuit-diagram.drawio) | [Hardware close-ups](documentation/MEDIA.md#hardware-pictures)

### Why we used two different boards

Our original plan was to use two LPC1768 boards. The second one had old interface firmware (16457), timing problems and a serial connection that wasn't working. Dr. Rasheed gave us a Nucleo-F411RE to use as Board B instead.

## How it works

Board A counts entries locally. Board B sends its running exit total to Board A, which calculates how many new exits occurred and sends its updated occupancy back to Board B. Both boards keep sampling their sensors while wireless communication is in progress.

The secure firmware uses three communication protocols: authentication, key exchange and data exchange. We use fixed 128-bit classroom demo keys and nonces made from the board ID, boot number and message counter. Board A shares the audio key during key exchange. The audio data is encrypted, split into radio packets, reassembled and checked before replacing a sound.

See [Security integration](documentation/SECURITY-INTEGRATION.md) for the protocol and key details.

## Testing and results

We tested the individual components, the software on a computer, and the complete system on both boards. All 19 basic hardware tests passed, and we later tested the encrypted counting system and all three wireless sound updates successfully.

| Problem we ran into | What we changed |
| --- | --- |
| Exits sometimes caused false entries | Increased the sensor debounce from 20 ms to 200 ms |
| Encrypted exits took about 3-4 seconds to update the display | Optimized the AE state shift to work a byte at a time; exit updates now take less than a second |
| False entries returned with the longer replacement exit sound | Shortened each of its two notes to 80 ms |
| Occasional loss of secure communication | The boards automatically reconnect and resume exchanging counts; the demo shows one recovery |

The cause of the occasional radio interruptions and the exact electrical cause of the false entries are still unknown. Our keys are public demo values and boot numbers must be tracked manually. The project is a classroom prototype.

[Detailed report notes and test results](documentation/REPORT-INFO.md) | [Test recordings and pictures](documentation/MEDIA.md)

## Building and running

We used Mbed Studio with Mbed OS 6.17.0. The final encrypted code for both boards is in `firmware/`.

1. Create or open an Mbed OS 6.17.0 project and copy all 15 files from [`firmware/Shared/`](firmware/Shared/) into its application folder.
2. For Board A, copy all five files from [`firmware/LPC1768/`](firmware/LPC1768/) into the same folder. Select the `LPC1768` target, build and flash.
3. For Board B, copy `main.cpp` from [`firmware/NUCLEO-F411RE/`](firmware/NUCLEO-F411RE/) instead. Remove the LPC display and buzzer files if reusing the same Mbed project. Select the `NUCLEO_F411RE` target, build and flash.
4. Open both boards in Tera Term and enter a new positive boot number on each board. Use a previously unused number for each board with the same keys. Both boards can use the same number because their board IDs differ.
5. Wait for authentication and key exchange to complete. Block the entry or exit beam to count someone. Hold the blue button on Board B for about half a second and release it to send a new sound (entry, exit, warning, then back to entry).

Keep one `main.cpp` in each Mbed project, along with the shared files and any drivers needed for that board. Reset both boards together to start a fresh counting session, using fresh boot numbers. The normal capacity is set in `firmware/Shared/counter.h`.

[Detailed build and setup instructions](documentation/BUILD-AND-RUN.md) | [Run the computer tests](tests/README.md)

## Repository layout

| Folder | Contents |
| --- | --- |
| [`firmware/LPC1768/`](firmware/LPC1768/) | Final Board A main, display and buzzer drivers |
| [`firmware/NUCLEO-F411RE/`](firmware/NUCLEO-F411RE/) | Final Board B main |
| [`firmware/Shared/`](firmware/Shared/) | AE, authentication, key exchange, audio transfer, radio driver and setup, counting and packet logic, secure startup |
| [`tests/`](tests/) | Computer tests for AE, audio and counting |
| [`documentation/`](documentation/) | Build instructions, circuit diagram, report notes, tests and security details |
| [`assets/`](assets/) | Hardware pictures, GIFs and demo recordings |
| [`archive/`](archive/) | Earlier plaintext counting firmware and component tests |

## Team members

[Erik Barbieri](https://github.com/erikbarbieri), [Hudson Boles](https://github.com/HBCodin), [Tyler Byars](https://github.com/Buy-Ers), [Esra Gurbuz](https://github.com/EsraGurbuz), and [Samuel Rubio](https://github.com/Sotek17).

## Third-party code

The `nRF24L01P` driver files were originally written by Owen Edwards (2010) and include a GNU GPL v3-or-later license notice. The original copyright and license notices are kept in those files.
