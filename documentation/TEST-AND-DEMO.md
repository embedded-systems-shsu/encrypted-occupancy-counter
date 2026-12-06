# Tests and demo stuff

## Basic hardware tests (Dec 5-6)

All 19 basic hardware checks passed with both boards running the counting code and a 200 ms debounce time. See REPORT-INFO.md for the results and the issues we ran into. Screenshots and videos from Erik's tests are in Discord. The capacity was restored to 9999 after testing the warning and FULL display at 10.

## Remaining tests

| Test | Expected behavior |
|---|---|
| Completed AE engine (computer tests) | Expected ciphertext/tag match, decryption works, changed data rejected |
| Authentication | Both boards verify the exchange |
| Restart both boards with a new boot number | Authentication and key exchange work again |
| Key exchange | Both boards agree on the key |
| Encrypted count with valid tag | Count updates and ACK is received |
| Wrong key, changed tag or replay during a connection | Message rejected or ignored without changing occupancy |
| Encrypted sound update | New sound plays |
| Corrupted or incomplete sound update | Previous sound retained |
| Repeat the basic hardware tests with encryption enabled | Counting, display, sounds and idle animation still work |
| Leave both boards running and test again | Wireless counts continue updating |

The computer counting tests also cover duplicate and skipped exit totals. We can check those with the final radio code if possible.

## Demo

For the demo we can show the setup, entry/exit counting, FULL/idle display, authentication and encrypted messages, and the sound update. The live demo and recorded video are separate. We'll use the actual results and pictures for the report.
