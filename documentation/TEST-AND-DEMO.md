# Tests and demo stuff

See [REPORT-INFO.md](REPORT-INFO.md) for detailed results, test commands, problems we encountered and their fixes. The [hardware pictures and recordings](MEDIA.md) include our earlier component and plaintext tests as well as the final encrypted demo.

The final encrypted firmware is in [`firmware/`](../firmware/). See [BUILD-AND-RUN.md](BUILD-AND-RUN.md) for the Mbed setup and [tests/README.md](../tests/README.md) for the computer test commands. The earlier hardware test programs are in [`archive/`](../archive/).

## Basic hardware tests (Dec 5-6)

All 19 basic hardware checks passed with both boards running the plaintext counting code and a 200 ms debounce time. We used a temporary capacity of 10 for the warning and FULL tests and restored 9999 after the basic tests.

## Final encrypted tests (Dec 6)

| Test | Result |
|---|---|
| AE engine computer tests | Expected ciphertext and tag match; decryption works; changed data rejected |
| Audio computer tests | Fragmentation, reassembly, invalid data and repeated update checks passed |
| Counting computer tests | Debounce, underflow, duplicate exit totals and packet size checks passed |
| Authentication and key exchange on the boards | Passed |
| Encrypted counts and display | Passed; exits update in less than a second after the AE optimization |
| Three wireless sound updates | Passed after shortening the replacement exit sound |
| Automatic reconnection | Observed during the demo; missed exits were processed after reconnecting |
| Counting, warning, FULL and idle animations | Demonstrated on the encrypted firmware |

The rejection tests above were computer tests. We did not measure long-term radio reliability or perform a formal hardware security evaluation. Occasional connection losses still occur and their cause is unknown.

## Recorded demo

[Watch the captioned demo](../assets/videos/00-encrypted-occupancy-counter-demo.mp4) (3:15). Capacity was temporarily set to 10 for recording. The repo default is 9999.

| Time | Feature |
|---|---|
| 0:00 | Both boards start and authenticate |
| 0:10 | Entries and exits |
| 0:26 | Temporary disconnection and recovery |
| 0:37 | Exit at zero |
| 0:50 | Capacity warning and FULL |
| 1:02 | Exits from FULL |
| 1:25 | Directional idle animations |
| 1:42 | Wireless entry sound update |
| 2:07 | Wireless exit sound update |
| 2:22 | Wireless warning sound update |
| 2:49 | Board A and Board B terminal logs |

