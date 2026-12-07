# Hardware pictures and test recordings

[Back to the project README](../README.md)

These pictures and recordings show our hardware, the early component tests, the plaintext counting tests and the final encrypted system. See [REPORT-INFO.md](REPORT-INFO.md) for the full testing notes.

## Final encrypted demo

[Watch the full captioned demo](../assets/videos/00-encrypted-occupancy-counter-demo.mp4) (3:15, with sound). We used a temporary capacity of 10 to show the warning and FULL behavior.

[![Terminal logs from the final encrypted demo](../assets/secure-terminal-log.jpg)](../assets/secure-terminal-log.jpg)

*The Tera Term logs show successful authentication, count exchanges, sound updates and automatic reconnection.*

## Hardware pictures

| Board A - LPC1768 | Board B - NUCLEO-F411RE |
| :---: | :---: |
| [![Board A setup](../assets/board-a-lpc1768.jpg)](../assets/board-a-lpc1768.jpg) | [![Board B setup](../assets/board-b-nucleo-f411re.jpg)](../assets/board-b-nucleo-f411re.jpg) |
| [![Board A overhead](../assets/board-a-overhead.jpg)](../assets/board-a-overhead.jpg) | [![Board B overhead](../assets/board-b-overhead.jpg)](../assets/board-b-overhead.jpg) |

| Display and breadboard wiring | Split entry sensor pair |
| :---: | :---: |
| [![Board A wiring](../assets/board-a-display-wiring.jpg)](../assets/board-a-display-wiring.jpg) | [![Entry sensor transmitter and receiver](../assets/entry-sensor-pair.jpg)](../assets/entry-sensor-pair.jpg) |

[Hardware packed for transport](../assets/hardware-packed.jpg)

[Full circuit diagram](circuit-diagram.png) | [Editable draw.io file](circuit-diagram.drawio)

## Early component tests

### LED and buzzer test (Board A)

Testing the display/LED and PWM buzzer on the LPC1768. Turn on the sound for the buzzer.

<!-- VIDEO_01: paste attachment URL on its own line below. -->

[Video file](../assets/videos/01-led-and-buzzer-test.mp4)

### Entry sensor test (Board A)

Testing the split photoelectric sensor and its output on the LPC1768.

<!-- VIDEO_02: paste attachment URL on its own line below. -->

[Video file](../assets/videos/02-entry-sensor-test.mp4)

### Exit sensor test (Board B)

Testing the combined photoelectric sensor and its output on the Nucleo.

<!-- VIDEO_03: paste attachment URL on its own line below. -->

[Video file](../assets/videos/03-exit-sensor-test.mp4)

### Radio communication test

Verifying that the nRF24L01+ radios can exchange information between both boards.

<!-- VIDEO_04: paste attachment URL on its own line below. -->

[Video file](../assets/videos/04-radio-communication-test.mp4)

## Plaintext system tests

We tested the basic counting system before integrating the encryption. These recordings are from that earlier stage of development.

### False entries during exits (before the fix)

Breaking the exit beam sometimes caused extra entries on Board A. We increased the debounce time to 200 ms, which resolved the issue during our basic tests. We later shortened the wireless replacement exit sound after the issue returned.

<!-- VIDEO_05: paste attachment URL on its own line below. -->

[Video file](../assets/videos/05-false-entry-bug.mp4)

### Counting and underflow protection

Entries increase occupancy, exits decrease it, and an exit at zero leaves the count at zero.

<!-- VIDEO_06: paste attachment URL on its own line below. -->

[Video file](../assets/videos/06-plaintext-counting-and-underflow.mp4)

### Near-capacity warning and FULL

Testing the warning and FULL behavior with a temporary capacity of 10.

<!-- VIDEO_07: paste attachment URL on its own line below. -->

[Video file](../assets/videos/07-plaintext-capacity-warning.mp4)
