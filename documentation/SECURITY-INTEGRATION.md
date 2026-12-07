# Security integration

Hudson wrote the original authentication, data exchange and key exchange functions (now in `firmware/Shared/`). Erik connected them to the shared AE engine and the radio setup. Tyler wrote AE parts A-C, and Erik wrote parts D-G. The state shifting loop was later optimized to work a byte at a time.

## Communications

Board B starts the exchanges and Board A responds. Both boards use our existing 24-byte radio setup. Each security packet has a 4-byte header (protocol code, step and fragment index) and 20 bytes for the encrypted frame. The frame contains a 12-byte nonce, ciphertext and 8-byte tag. The protocol, step, data length and handshake nonces are included in the associated data.

- Authentication (0xAAAA): Board B sends an encrypted challenge under K1. A returns the challenge encrypted under K1. B checks it and sends an authenticated ACK.
- Key exchange (0xBDEF): B sends a request. A sends its fixed key Kr encrypted under KTx. B sends the key back encrypted under K1. A compares it and sends an authenticated ACK under Kr.
- Data exchange (0xD5AB): Each board encrypts its timestamped counter packet under K1. The receiver checks the tag and sends an encrypted ACK containing the accepted packet's nonce. B sends exits first, then A sends its entry count and occupancy.

## Keys and nonces

Both boards have fixed 128-bit keys K1 and KTx in auth_keys.h. Board A has a third fixed key, Kr, in its secure main. Board B receives Kr during key exchange and stores it in sessionKey. We use K1 for authentication and counter data, KTx for sending Kr, and Kr for audio. The counter exchange follows the key choice in Dr. Rasheed's data exchange diagram.

Each 12-byte nonce contains a 4-byte board ID, a 4-byte boot number and a 4-byte message counter (little-endian). At startup we enter a new positive boot number in Tera Term. Both boards can use the same number, since their IDs are different. For example, use 1 on both boards for the first run and 2 on both for the next. Never reuse a boot number on the same board while using the same keys, even after reflashing. The message counter increases for each encryption and also supplies the changing authentication challenge. Reconnecting without restarting keeps the counter going.

The receiver checks the peer nonce prefix and counter during an established connection. The authentication nonces are also part of the associated data. Our keys are public classroom demo values, and the challenge is predictable. Boot numbers are tracked manually, so reusing one can repeat nonces. We do not have persistent replay tracking across restarts or production-level key management.

The final encrypted mains are in `firmware/LPC1768/` and `firmware/NUCLEO-F411RE/`. Both use the files in `firmware/Shared/`. The earlier plaintext mains are in `archive/plaintext-counting/` for hardware testing. Sensor counting runs in a separate thread so the board can keep sampling while waiting for radio responses. If a secure exchange fails, both boards try to authenticate again without clearing their counts. Both boards still need to start a new counting session together if either is reset.

Two small fixes to the provided radio driver: check the RX FIFO's reported pipe even after the receive flag is cleared, and stop waiting after 100 ms if a transmit never finishes. These are potential reliability improvements; the earlier radio outage's cause is still unknown.

The completed AE engine passed our computer tests, and the secure exchanges worked on both physical boards. See [REPORT-INFO.md](REPORT-INFO.md) for the results and limitations.

## Audio

Samuel wrote audio_task5.cpp and audio_task5.h, including the packet format and the code for splitting and putting sounds back together. Erik connected his callbacks to the AE functions using Kr and to the radio functions. The sound ID, sequence, version and length are checked with the authentication tag. Old updates within the connection are rejected. Esra's buzzer_load_sound() checks and loads the new notes.

Board B uses its blue user button to send a new sound to Board A. Hold the button for about half a second and release it. Each successful update moves to the next sound (entry, exit, warning, then back to entry). The replacement notes are in sendSound() in `firmware/NUCLEO-F411RE/main.cpp`. Each note is a frequency in Hz and a duration in ms. Samuel's code supports up to 16 notes per sound and uses up to six 24-byte packets. The current button presets use two notes each.

B tells A that a sound update is coming in its encrypted counter packet. After the regular counter exchange, B sends the encrypted sound and A sends back an encrypted result. Both sensor threads keep counting during the transfer.

All three wireless sound updates worked on the boards. The replacement exit sound was shortened to two 80 ms notes to prevent false entries during exits.
