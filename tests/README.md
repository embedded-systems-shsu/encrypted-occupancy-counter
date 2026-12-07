# Computer tests

These C++ tests run on a computer without Mbed or either board. They use the shared code in `firmware/Shared/`.

From the repo root (with g++ installed):

```sh
g++ -std=c++11 -O2 -I firmware/Shared tests/ae_test.cpp firmware/Shared/ae.cpp -o ae_test
./ae_test
g++ -std=c++11 -O2 -I firmware/Shared tests/audio_test.cpp firmware/Shared/audio_task5.cpp firmware/Shared/ae.cpp -o audio_test
./audio_test
g++ -std=c++11 -O2 -I firmware/Shared tests/counter_test.cpp -o counter_test
./counter_test
```

- `ae_test.cpp`: expected ciphertext and tag, encryption/decryption, rejection of modified data and message lengths.
- `audio_test.cpp`: encrypted sound fragmentation, reassembly, loading and rejection of modified or repeated updates using test callbacks.
- `counter_test.cpp`: sensor debounce, occupancy, duplicate exit totals, capacity and packet size.

See [our test results](../documentation/TEST-AND-DEMO.md) for the hardware tests and recorded demo. Keep these computer test files out of the Mbed project.
