# Security integration

Hudson's auth.cpp and auth.h are in AuthTest/. Tyler and Erik are working on the AE engine, and Samuel wrote the audio transfer code.

## AE engine

Dr. Rasheed's PDF has seven parts: keyed permutation, initialization, associated data, encryption, tag generation, decryption and verification. The key is 16 bytes, nonce is 12 bytes, state is 16 bytes and tag is 8 bytes. Plaintext and associated data are each shorter than 250 bytes.

We can use the same encrypt/decrypt functions for Hudson's communications code and Samuel's audio code. We need to agree on the function arguments, bit order and partial blocks. A failed tag check should discard the message. Each nonce needs to be unique for its key.

## Communications

- startVerify() / respondVerify(): authentication (0xAAAA).
- sendData() / receiveData(): encrypted data exchange and ACK (0xD5AB).
- start_keys() / respond_keys(): key exchange (0xBDEF).

Both new mains use my_nrf24l01p, the same radio name Hudson uses. A few things to work through with Hudson when we connect the AE engine:

- auth.h declares is_valid() but auth.cpp uses isValid() and has an is_valid variable. The data/DATA names also differ.
- Fill in the encryption, decryption, tag and key/nonce handling. Some of the buffers still need to be filled before they are used. Return the verified data to the caller.
- The current timeout is 10 ms. We can check how much time the boards actually need for a response.
- Our counting and audio packets are 24 bytes. Hudson sends the codes, ciphertext and tags separately. The current radio setup uses fixed-size packets, so we need to agree on how to send those pieces, including the nonce and timestamp.
- Decide which board starts each exchange and how we handle sensor readings while waiting for a response. Verify tags before using the data or sending an ACK. Check for repeated messages.

The current counting mains use plaintext packets while we get the AE and communications code together.

## Audio

Samuel's audio_task5 files already have callbacks for encryption, decryption and sending packets. Esra tested them with dummy encryption and her buzzer driver. Her suggestions were to protect the sound ID with the tag and reject replayed messages. The sequence number used for replay checks also needs to be protected.

We need to connect the real AE functions, make the sender usable on the Nucleo and confirm the LPC received and loaded the sound.
