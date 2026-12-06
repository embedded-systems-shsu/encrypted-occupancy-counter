# Counting tests

A small C++ test for the beam and counter logic in counter.h and the packet size in packet.h. It runs on a computer without Mbed or the boards.

From the repo root (with g++ installed):

```
g++ -std=c++11 -I . tests/counter_test.cpp -o counter_test
./counter_test
```
