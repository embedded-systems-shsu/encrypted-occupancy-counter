# Report info - some notes Esra and Tyler can use for the report

Plz generally follow Dr. Rasheed's template on Blackboard and keep using our existing report. Both the basic counting system and the final encrypted system have now been tested on the actual boards. The notes below include the original problems, our fixes and the final results from Dec 6. Use the secure version for the final implementation section of the report.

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

The LPC sensor reads 1 when blocked, and the Nucleo sensor reads 0 when blocked. The 5642AS display is common cathode. We use eight 330-ohm segment resistors and four NPN transistors with 1-kilohm base resistors for digit selection. We only have one display and buzzer, both on Board A. Erik finished the circuit diagram and shared it with the team. It is in documentation/circuit-diagram.png, with the editable version in documentation/circuit-diagram.drawio. The diagram groups pins by function instead of matching their physical positions. Board A uses a 3.3 V regulator to condition the receiver output (9 V when high) before p11. Board B uses a pull-up on the sensor output going to D15.

Our nRF24L01+ radios use Owen Edwards' driver, address 0x1F22676D90, -6 dBm output power, a 2000 kbps data rate and 24-byte radio packets in both the basic and secure versions.

## Basic counting code

The software waits for a beam to be blocked for 200 ms before counting someone. The beam has to clear for 200 ms before another blockage can count. This helps with brief changes in the sensor signal and prevents counting someone multiple times if they stay in the beam.

Board A adds to its entry count. Board B sends its running exit total every 200 ms along with its timestamp (milliseconds since startup). Board A compares that total with the last one it received to calculate how many new exits occurred. Sending the total helps recover from missed packets and prevents duplicate packets from subtracting twice. Board A adds the positive entry count and negative exit count, ignores exits beyond the current occupancy, and sends its entry total and displayed occupancy back to Board B. Counts are kept in RAM. Both boards are reset together to start a new session.

Esra wrote the display and buzzer drivers. The display updates one digit at a time in a separate thread, shows FULL at the configured capacity, blinks near capacity and shows moving dashes in the last direction after more than 10 seconds without a count change in normal mode. The buzzer plays different sounds for entering, exiting and the capacity warning. Sound playback also runs in a separate thread. New sound data uses 4 bytes per note (2 for frequency in Hz and 2 for duration in ms, little-endian).

The normal display capacity is 9999, but the internal occupancy can keep increasing. The display warning begins at 90% of capacity and clears below the integer threshold of 85% (hysteresis). With a capacity of 10, the warning begins at 9 and clears at 7 or below; FULL has priority at 10 and above. An additional entry while FULL still counts internally, so the display remains FULL until enough exits occur. With separate entry and exit sensors, we can't reliably tell if someone reverses direction at the same sensor. Missed radio messages can also cause count ordering problems when entries and exits occur during a disconnection.

## False entries during exit events (Dec 5)

During our first tests with both boards running the basic counting code, entries worked correctly, but breaking the exit beam sometimes caused Board A to count an extra entry even though its entry beam was clear. Sometimes the exit worked normally, sometimes one extra entry followed the exit, and sometimes several extra entries were counted in a row. The extra entries could stop on their own or after another real entry or exit.

We suspected that the entry sensor signal might be unstable, possibly from electrical noise, the buzzer, the display, or the sensor output circuit. We tried increasing the debounce time in counter.h first. Both the blocked and clear readings have to remain stable for this amount of time. Here are the results Erik observed on the boards:

| Debounce time | Result |
|---|---|
| 20 ms | Exits often caused false entries, sometimes several in a row. |
| 100 ms | Each exit consistently caused one false entry, so occupancy effectively stayed the same. |
| 200 ms | Entries and exits worked correctly, with no false entries observed during the test. |

We kept the debounce time at 200 ms. This also helps avoid counting someone twice if the beam briefly clears between their legs. A blockage shorter than 200 ms may be missed, and two people passing through very close together may be counted as one. Erik later tested actual walk-throughs with the 200 ms setting, and they worked correctly.

The longer debounce time resolved the behavior we observed. We did not isolate the buzzer or display, measure the sensor signal, or confirm the electrical cause. The issue later returned with a longer replacement exit sound; see the Dec 6 fix below. Further investigation could include checking the sensor wiring, grounding and signal voltage and running the code with the buzzer or display disabled.

## Display compilation issue (Dec 5)

When building the LPC code in Mbed Studio, we got errors because MODE_NORMAL in Esra's display.cpp had the same name as a value used in Mbed's CAN library. We renamed the three display modes to DISPLAY_NORMAL, DISPLAY_WARNING and DISPLAY_FULL. The LPC built and ran after this change. The display logic stayed the same.

## Radios stopped communicating (Dec 5-6)

After taking a break during testing, both boards could still detect their own sensor events, but the wireless counts stopped updating. Board B counted exits locally and Board A still counted entries, but exits no longer changed the occupancy on Board A.

Erik unplugged both boards for 10 seconds and then powered them back on. Communication started working again, and all of the basic hardware tests below passed afterward. No radio code changes or wiring changes were needed for this recovery. We don't know why communication stopped. During secure integration, we made two small preventive changes to the radio driver: check the RX FIFO even when the receive flag has been cleared, and stop waiting for a transmit after 100 ms. These changes help avoid leaving unread packets or waiting indefinitely, but we did not establish that either caused the original outage. The final secure version also has automatic reconnection (see below). Resetting just one board can also cause the running exit totals to get out of sync, so we reset both boards when starting a new counting session.

## Security and audio

Hudson wrote the original authentication, data exchange and key exchange code in the original AuthTest/ folder (now in firmware/Shared/). Erik integrated it with the AE engine and radio driver. Tyler completed AE parts A-C (keyed permutation, initialization and associated data processing), and Erik implemented parts D-G (encryption, tag generation, decryption and verification) and the shared AE functions. Samuel wrote the audio transfer code and Erik connected it to the AE and radio functions and Esra's buzzer driver. Esra also tested the original audio code using dummy encryption before the AE engine was ready.

The AE engine in ae.cpp uses a 128-bit state and key, a 96-bit nonce and a 64-bit authentication tag. It processes data in 4-byte blocks, including partial final blocks, and uses least-significant-bit-first bit ordering. It supports up to 249 bytes of plaintext and 249 bytes of associated data, which is enough for our messages. The decrypt function verifies the tag before copying plaintext to the caller. Tyler's original implementation passed our computer tests when he finished it on Dec 6. We later optimized the shifting loop (see below).

For the secure code, both boards have fixed 128-bit keys K1 and KTx. Board A also has a fixed key Kr, which it sends to Board B through the private key exchange protocol. We use K1 for authentication and encrypted counter data as shown in Dr. Rasheed's PDF, KTx to transfer Kr, and Kr for encrypted audio updates. The 96-bit nonce contains a 4-byte board ID, 4-byte boot number and 4-byte increasing counter (little-endian). A new positive boot number is entered through Tera Term each time a board starts.

### Secure communication

- Authentication (0xAAAA): Board B sends an encrypted challenge under K1. Board A echoes the challenge under K1, and B checks it and sends an authenticated ACK.
- Private key exchange (0xBDEF): B requests Kr, A sends Kr encrypted under KTx, B echoes Kr under K1, and A confirms with an ACK under Kr.
- Data exchange (0xD5AB): B sends its timestamped running exit total under K1, and A sends its timestamped entry total and occupancy under K1. Each receiver verifies the tag and sends an encrypted ACK containing the nonce of the accepted message.

We use the same 24-byte counter structure as in the basic version, but encrypt it before transmitting. An encrypted frame contains a 12-byte nonce, ciphertext and an 8-byte tag. It is split into 24-byte radio packets with a 4-byte header and up to 20 bytes of frame data per packet. The protocol, step, data length and relevant handshake nonces are authenticated as associated data. Within an established connection the receiver checks the peer's nonce prefix and increasing counter to reject old messages. Both boards continue reading their sensors in separate threads while radio exchanges are in progress. Board B waits 200 ms after each successful loop, in addition to the time needed for encryption and radio communication.

If a secure exchange fails, the boards clear the session state and retry authentication and key exchange without clearing occupancy or running sensor totals. The cumulative exit total lets Board A process missed exits once communication resumes. This helps with temporary interruptions but does not guarantee exact count ordering when entries and exits happen during a disconnection. Resetting either board is different from reconnecting: both boards should be restarted together to begin a new counting session.

### Wireless audio updates

Board B sends encrypted note data to Board A using Kr. Samuel's packet format has a 10-byte header and up to 14 bytes of encrypted frame data per radio packet. A sound can contain up to 16 notes (64 bytes), requiring up to six radio packets after adding the nonce and tag. The two-note demo sounds use two radio packets. The receiver reassembles fragments, ignores duplicate fragments, checks the authenticated sound ID, sequence, version and length, and rejects old updates within the connection. Esra's buzzer_load_sound() validates every note before replacing the old sound. The old sound remains if the data is rejected.

Board B signals an upcoming audio update in its encrypted counter packet. After the normal counter exchange it sends the sound data, and Board A sends an encrypted success or failure result. Hold the blue user button on Board B for about half a second and release it. Each successful transfer advances to the next sound (entry, exit, warning, then back to entry). If the update fails, press the button again. The terminal shows which sound was updated, and the new sound is played on the next corresponding event. These are preset replacement sounds stored in sendSound() in the secure Nucleo main.

| Sound | Original notes (Hz / ms) | Final replacement notes (Hz / ms) |
|---|---|---|
| Entry | 1000/100, silence/40, 1500/150 | 500/200, 1800/300 |
| Exit | 1500/100, silence/40, 1000/150 | 1800/80, 500/80 |
| Warning | Three 2500/150 tones separated by 100 ms gaps | 1200/200, 2200/300 |

The fixed keys are public classroom demo values, the challenge is predictable, and boot numbers are tracked manually. Reusing a boot number can repeat nonces, and we do not have persistent replay tracking across restarts or production-level key management. These are limitations of our classroom implementation to keep things simpler than they would be in a real production system.

## Basic hardware test results (Dec 5-6)

Erik built and flashed both boards in Mbed Studio with the display naming fix and the 200 ms debounce time. After the power cycle mentioned above, all 19 basic hardware checks passed on our actual setup.

| Test | Result |
|---|---|
| LPC1768 compilation and flashing | Passed |
| Nucleo compilation and flashing | Passed |
| Entry detection | Passed |
| Exit detection | Passed |
| Two-way wireless communication | Passed |
| Basic counting sequence | Passed |
| Exit at zero | Passed |
| Hold entry beam blocked | Passed |
| Hold exit beam blocked | Passed |
| Entry and exit sounds | Passed |
| Idle animation after entry | Passed |
| Idle animation after exit | Passed |
| 20 entries and 20 exits | Passed |
| Actual walk-throughs | Passed |
| Near-capacity warning | Passed |
| FULL display | Passed |
| Exit while FULL | Passed |
| Warning clears | Passed |
| Restore capacity | Passed |

We used a temporary capacity of 10 to test the warning and FULL behavior, then restored the capacity to 9999. Erik took screenshots and videos during testing and is sharing them in Discord with descriptions for the report.

These results cover the basic system using plaintext wireless messages. The final secure hardware results are listed separately below. The temporary radio communication issue was resolved by power cycling during basic testing.

The November 28 repo mains were used for the original hardware tests. The counting logic also has a small computer test in tests/counter_test.cpp for debounce, counting, duplicate and missed exit totals, capacity and packet size.

## Secure firmware startup issue (Dec 6)

When Erik first flashed the secure firmware to Board B, Mbed Studio reported success and the programmer LED flashed normally, but Tera Term still printed "Board B ready (plaintext test)". Board A was correctly asking for a boot number. That message only exists in the basic Nucleo main, which showed that Board B was still running the plaintext firmware, rather than failing at encryption or authentication.

The troubleshooting steps were to check that the main came from the original secure/NUCLEO-F411RE/ folder (now firmware/NUCLEO-F411RE/), save the files, rebuild for the correct target (deleted its generated BUILD folder), flash again and reset the board with the correct Tera Term port open. Erik confirmed that the secure firmware then worked. The final encrypted mains are now in firmware/ and the basic mains are in archive/plaintext-counting/ to make this easier to avoid.

## Improving encryption performance (Dec 6)

During the first successful encrypted hardware tests, exits took around 3-4 seconds to update the display on Board A. Tyler's original keyed permutation correctly implemented Dr. Rasheed's equation, but shifted each of the 127 existing state bits individually on every round before inserting the feedback bit. This was expensive because each AE operation calls the permutation many times, and a normal two-way counter exchange needs eight AE operations (encrypt and decrypt two data messages and two ACKs).

Erik changed only the state shifting portion of the permutation to work on eight bits at a time. The state still shifts by exactly one bit per round: each byte is shifted right, and the low bit of the next byte moves into the high bit of the current byte. The last byte receives the same feedback bit Tyler calculated. This reduces the number of state updates per round from 128 individual bit updates to 16 byte updates. The feedback equation, state size, rounds and the rest of the AE algorithm stayed the same.

| Measurement | Original bit-by-bit code | Optimized byte-by-byte code |
|---|---|---|
| Exit event to display update (hardware observation) | About 3-4 seconds | Less than 1 second |
| AE work for one complete counter exchange (computer benchmark, g++ -O2, radio excluded) | About 26.92 ms | About 1.14 ms |
| Ciphertext and tag | Same expected results | Same expected results |

Erik estimated a ~10x improvement from observing the boards, but the physical timings were not measured precisely, so use the 3-4 second and less-than-one-second observations as the hardware results. All existing tests passed and 100 additional old-versus-new AE comparisons produced identical ciphertexts and tags. Cross-version encryption/decryption also worked in the computer tests. The optimized version was flashed to both boards and tested successfully.

## Occasional secure disconnections and recovery (Dec 6)

The first secure version sometimes lost communication and had to authenticate again. Slow encryption was a possible contributor because most frame waits time out after 3 seconds (6 seconds for the initial authentication request). We tried the faster AE code before changing any timeout values. The optimized system is much more responsive, but occasional disconnections still occur. The cause has not been isolated; packet loss, radio conditions and timing are possible contributors.

During the recorded demo, Board B registered three more exits after the display was at 1. Communication temporarily stopped. Both boards recovered automatically and Board A updated the display to 0, as expected. This demonstrates recovery without manually resetting either board, and the running exit total allowed the missed count to be applied.

## False entries after wireless exit sound update (Dec 6)

The original entry and exit sounds worked with the 200 ms sensor debounce. However, after the second wireless sound update, each exit caused a false entry on Board A, similar to the problem we saw in the basic tests. The original exit sound has two tones lasting 100 and 150 ms, with a 40 ms gap. The first replacement sound used two continuous tones (1800 Hz for 200 ms and 500 Hz for 300 ms), for a total of 500 ms.

We suspected that the longer continuous buzzer signal interfered with the entry sensor long enough to get through the debounce. We wanted to avoid increasing debounce further because it could cause short real beam blockages to be missed. Erik shortened the two replacement tones to 80 ms each (160 ms total) in what is now firmware/NUCLEO-F411RE/main.cpp, leaving both frequencies and all other code unchanged. This only required a new build for Board B. The updated sound remained distinguishable, and Erik confirmed that the false-entry problem was resolved on the physical setup.

We have not confirmed the exact electrical mechanism with measurements, so plz describe buzzer-related interference as a suspected cause. The tested solution was just shortening the replacement exit sound.

## Final computer test results (Dec 6)

The three existing C++ test programs were run again against the final repo snapshot (including the byte-based AE and shortened exit sound). All passed!

| Test | What passed |
|---|---|
| tests/ae_test.cpp | Expected ciphertext and tag, encryption/decryption, altered ciphertext/tag/AD/nonce/key rejection, unchanged output on rejected ciphertext, empty and partial messages, lengths up to 249 bytes and rejection of 250 bytes |
| tests/audio_test.cpp | Six-packet 16-note sound, altered sound ID/sequence/ciphertext rejection, out-of-order and duplicate fragments, reassembly/loading, repeated update rejection and two-packet two-note sound |
| tests/counter_test.cpp | Debounce, held beam, brief gaps, blocked-at-start behavior, cumulative/duplicate exit totals, exit at zero, capacity and 24-byte packet size |

The AE expected values came from a separate implementation of our interpretation of Dr. Rasheed's steps. The audio test uses the actual AE engine with test callbacks and in-memory packets, so it checks the audio logic but is not a physical radio test. The tests can be reproduced from the repo root with g++:

```sh
g++ -std=c++11 -O2 -I firmware/Shared tests/ae_test.cpp firmware/Shared/ae.cpp -o ae_test
./ae_test
g++ -std=c++11 -O2 -I firmware/Shared tests/audio_test.cpp firmware/Shared/audio_task5.cpp firmware/Shared/ae.cpp -o audio_test
./audio_test
g++ -std=c++11 -O2 -I firmware/Shared tests/counter_test.cpp -o counter_test
./counter_test
```

## Final encrypted hardware test results (Dec 6)

Erik tested the complete encrypted firmware on both boards. The initial performance problem and the false-entry problem after the exit sound update were resolved as described above. Erik reported that all other checks worked as expected and confirmed the final sound fix. The recorded demo shows many of the results directly.

| Test | Result |
|---|---|
| Both secure firmwares compile and flash | Passed |
| Authentication and private key exchange | Passed |
| Encrypted exit totals and return occupancy/status | Passed |
| Entry and exit count sequence | Passed |
| Exit at zero | Passed |
| Held entry and exit beams / actual walk-throughs | Passed (reported final regression checks) |
| 20 entries and 20 exits | Passed (reported final regression checks) |
| Original entry and exit sounds | Passed |
| Idle animations after entry and exit | Passed |
| Warning at 9, FULL at 10, continued entries while FULL | Passed with demo capacity of 10 |
| Exit while FULL and return to normal display | Passed |
| Wireless update of entry sound | Passed |
| Wireless update of exit sound | Passed after shortening the replacement tones |
| Wireless update of warning sound | Passed |
| Exit response time after AE optimization | Less than 1 second observed |
| Recovery from temporary connection loss | Passed in recorded demo; occasional disconnects remain |

The normal capacity in the repo is 9999. The final recorded demo used a temporary capacity of 10 so warning and FULL could be demonstrated without thousands of entries.

## Recorded demo evidence (Dec 6)

Erik recorded the final working system and added short captions without narration so the quiet buzzer could be heard. The original audio was preserved. The video is about 3 minutes and 15 seconds long. The timestamps below are useful for locating evidence in the video and for the experimental results section of the report.

| Time | Feature shown |
|---|---|
| 00:00 | Both Tera Term windows (A on left, B on right); boot number entry and successful connection |
| 00:10 | Three entries, occupancy increases to 3 |
| 00:18 | Two exits, occupancy decreases to 1 |
| 00:26 | Three further exits during a temporary disconnect; automatic recovery and occupancy reaches 0 |
| 00:37 | Exit at zero, occupancy remains 0 |
| 00:50 | Warning flash and sound at 9, FULL at 10, extra entry leaves display FULL |
| 01:02 | Exits bring occupancy from FULL to 2 and then 0 |
| 01:25 | Exit idle animation |
| 01:38 | Entry idle animation |
| 01:42 | First button hold, terminal confirmation and new entry sound |
| 02:07 | Second button hold, terminal confirmation and new exit sound |
| 02:22 | Third button hold, terminal confirmation and new warning sound |
| 02:49 | Board A terminal logs |
| 02:59 | Board B terminal logs |
| 03:12 | End of demonstration |

## User's manual notes (final secure version)

1. Power the sensors and connect both boards to USB. Use the wiring shown in the circuit diagram. Build with Mbed Studio, Mbed OS 6.17.0 and the correct target for each board.
2. Copy all the files in firmware/Shared/ into the Mbed project, along with the files in firmware/LPC1768/ for Board A or firmware/NUCLEO-F411RE/ for Board B. Only Board A needs the display and buzzer driver files. When using one Mbed project for both targets, keep only the appropriate main and driver files in the active project. See [BUILD-AND-RUN.md](BUILD-AND-RUN.md) for the file list and setup steps.
3. Open one Tera Term window for each board. Enter a new unused positive boot number on each board when prompted. Both can use the same number if it has not been used before on either board with these keys. Wait for "Authentication and key exchange complete" on both terminals.
4. Block the entry beam to increase occupancy and the exit beam to decrease it. Clear the beam between people. Counts stay at or above zero. The display shows warning blinking near capacity, FULL at capacity and moving dashes after about 10 seconds of inactivity in normal mode.
5. Hold the blue user button on Board B for about half a second and release it to send a sound update. Wait for the terminal confirmation. Successful updates cycle through entry, exit and warning. Trigger the corresponding event to hear the new sound.
6. If the secure connection is lost, allow the boards to retry. Check the serial logs, power and radio wiring if it does not recover. If a new counting session is needed, restart both boards together, enter fresh boot numbers and wait for authentication again. Counts and loaded sounds are in RAM and reset on restart; automatic reauthentication without restarting does not reset them.

For the report conclusion, the complete encrypted occupancy counter, display, buzzer and wireless sound updates worked on our physical setup. The main remaining limitations are occasional wireless interruptions, the 200 ms beam timing tradeoff, possible count ordering issues during interruptions, quiet buzzer output, and the simplified static key and manual nonce management.
