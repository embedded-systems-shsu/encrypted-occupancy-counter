# Security integration

Hudson wrote the original authentication, data exchange and key exchange functions in AuthTest/. Erik connected them to the shared AE engine and the radio setup. Tyler is working on AE parts A-C, and Erik wrote parts D-G.

## Communications

Board B starts the exchanges and Board A responds. Both boards use our existing 24-byte radio setup. Each security packet has a 4-byte header (protocol code, step and fragment index) and 20 bytes for the encrypted frame. The frame contains a 12-byte nonce, ciphertext and 8-byte tag. The protocol, step, data length and handshake nonces are included in the associated data.

- Authentication (0xAAAA): Board B sends an encrypted challenge under K1. A returns the challenge encrypted under K1. B checks it and sends an authenticated ACK.
- Key exchange (0xBDEF): B sends a request. A sends a new session key encrypted under KTx. B sends the key back encrypted under K1. A compares it and sends an authenticated ACK under the new session key.
- Data exchange (0xD5AB): Each board encrypts its timestamped counter packet under the session key. The receiver checks the tag and sends an encrypted ACK containing the accepted packet's nonce. B sends exits first, then A sends its entry count and occupancy.

Each board uses a fresh random boot seed entered through serial. Nonces have a boot prefix and increasing counter. The session uses both authentication nonces, and the receiver checks the peer prefix and increasing counter before accepting data. The two demo keys in auth_keys.h are public example keys for class. Both boards would need matching privately provisioned keys for actual security. The custom AE algorithm is from Dr. Rasheed's PDF and is intended for our course project.

The secure mains are in secure/. The basic mains remain available for hardware testing. Sensor counting runs in a separate thread so the board can keep sampling while waiting for radio responses. If a secure exchange fails, both boards try to authenticate again without clearing their counts. Both boards still need to start a new counting session together if either is reset.

Two small fixes to the provided radio driver: check the RX FIFO's reported pipe even after the receive flag is cleared, and stop waiting after 100 ms if a transmit never finishes. These are potential reliability improvements; the earlier radio outage's cause is still unknown.

The AE engine and secure hardware exchanges still need to be tested together after Tyler finishes A-C.

## Audio

Samuel wrote audio_task5.cpp and audio_task5.h, including the packet format and the code for splitting and putting sounds back together. Erik connected his callbacks to the session encryption and radio functions. The sound ID, sequence, version and length are checked with the authentication tag. Old updates are rejected. Esra's buzzer_load_sound() checks and loads the new notes.

Board B uses its blue user button to send a new sound to Board A. Hold the button for about half a second and release it. Each successful update moves to the next sound (entry, exit, warning, then back to entry). The replacement notes are in sendSound() in secure/NUCLEO-F411RE/main.cpp. Each note is a frequency in Hz and a duration in ms. Samuel's code supports up to 16 notes per sound and uses up to six 24-byte packets. The current button presets use two notes each.

B tells A that a sound update is coming in its encrypted counter packet. After the regular counter exchange, B sends the encrypted sound and A sends back an encrypted result. Both sensor threads keep counting during the transfer.

The complete AE engine and the audio transfer still need to be tested on the boards.
