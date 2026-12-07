# Building and running the final firmware

[Back to the project README](../README.md)

We used Mbed Studio with Mbed OS 6.17.0. Board A is the LPC1768 and Board B is the Nucleo-F411RE. The wiring is in our [circuit diagram](circuit-diagram.png).

## 1. Set up the Mbed project

Create or open an Mbed OS 6.17.0 project in Mbed Studio. We copied the application files directly into the project folder alongside the `mbed-os` library. All our includes work with this flat application file layout. Keep the existing Mbed library and project configuration.

If reusing an earlier project, remove old application files that are no longer needed. Keep one `main.cpp` in the build. Leave `archive/`, `tests/`, `assets/` and `documentation/` in the GitHub repo.

## 2. Copy the shared files

Both boards need all 15 files from [`firmware/Shared/`](../firmware/Shared/):

| Files | What they do |
| --- | --- |
| `ae.cpp`, `ae.h` | Authenticated encryption engine |
| `auth.cpp`, `auth.h` | Authentication, key exchange and data exchange |
| `auth_keys.h` | Shared demo keys |
| `auth_wire.cpp`, `auth_wire.h` | Encrypted radio frame transfer |
| `audio_task5.cpp`, `audio_task5.h` | Wireless sound packet handling |
| `counter.h`, `packet.h` | Counting and counter packet format |
| `nRF24L01P.cpp`, `nRF24L01P.h` | Radio driver |
| `radio_setup.h` | Radio setup |
| `secure_start.h` | Boot number input and timing helper |

## 3. Build Board A (LPC1768)

Copy all five files from [`firmware/LPC1768/`](../firmware/LPC1768/) into the same application folder:

- `main.cpp`
- `display.cpp` and `display.h`
- `buzzer.cpp` and `buzzer.h`

There should be 20 application files (15 shared + 5 for Board A). Select the `LPC1768` target, build and flash the LPC1768.

## 4. Build Board B (NUCLEO-F411RE)

Copy `main.cpp` from [`firmware/NUCLEO-F411RE/`](../firmware/NUCLEO-F411RE/) into its application folder along with the 15 shared files. If using the same Mbed project for both boards, replace Board A's `main.cpp` and remove `display.cpp`, `display.h`, `buzzer.cpp` and `buzzer.h` from the application folder before building Board B.

There should be 16 application files (15 shared + 1 for Board B). Select the `NUCLEO_F411RE` target, build and flash the Nucleo. The two boards can also have separate Mbed projects to make switching between them easier.

## 5. Start the system

1. Power the sensors and connect both boards to USB. Open a Tera Term serial window for each board using its own COM port.
2. Both boards should print `Enter a new boot number, then press Enter.` Enter a new positive number (1 to 4294967295) on each board. Keep track of the numbers you use. Both boards can use the same number because their board IDs differ, but a number must never be reused on the same board with the same keys, even after reflashing.
3. Board A waits for authentication, and Board B starts the exchange. Wait for `Authentication and key exchange complete` on both terminals.
4. Block and clear the entry and exit beams. Board A displays the current occupancy. The beams need to stay blocked and then clear for at least 200 ms each to count again.
5. Hold the blue user button on Board B for about half a second and release it. Wait for the terminal confirmation. Each successful update changes the next sound (entry, exit, warning, then back to entry).

If the connection is interrupted, the boards try to authenticate again and keep their counts. To start a new counting session, reset both boards together and enter fresh boot numbers. Counts and replacement sounds reset when the boards restart.

## Capacity and demo setup

The normal capacity is 9999 in `firmware/Shared/counter.h` (`OCCUPANCY_CAPACITY`). To demonstrate the warning and FULL behavior, we temporarily changed the capacity to 10 and rebuilt Board A. At 9 the display flashes and the warning sound plays. At 10 and above it shows FULL. Restore 9999 for normal use and keep the repo default at 9999.

## Troubleshooting

- If Board B prints `Board B ready (plaintext test)`, check that its main comes from `firmware/NUCLEO-F411RE/`, save the files and rebuild for the correct target. If needed, delete the generated build folder for that target and rebuild before flashing again.
- If the boards cannot authenticate, check the serial ports, boot numbers, power and radio connections. Both boards need the final firmware and matching shared keys.
- If the connection drops occasionally, give the boards time to reconnect. The exact cause of the interruptions is still unknown. Reset both together with fresh boot numbers if a new counting session is needed.

See [TEST-AND-DEMO.md](TEST-AND-DEMO.md) for our test results, [SECURITY-INTEGRATION.md](SECURITY-INTEGRATION.md) for how the encrypted protocols work, and [the computer tests](../tests/README.md) to test the shared code without hardware.
