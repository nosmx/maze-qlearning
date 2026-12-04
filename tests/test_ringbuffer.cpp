// test_ringbuffer.cpp: tests for RingBuffer<T>, the circular queue used for experience replay.
#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

#include "RingBuffer.h"

using namespace std;

int main() {
    // Test 1: a new buffer is empty
    RingBuffer<int> buffer(3);
    assert(buffer.size() == 0);
    assert(buffer.capacity() == 3);
    assert(buffer.empty());
    assert(!buffer.full());

    // Test 2: items are kept oldest first (first in, first out)
    buffer.push(1);
    buffer.push(2);
    buffer.push(3);
    assert(buffer.size() == 3);
    assert(buffer.full());
    assert(buffer.at(0) == 1);
    assert(buffer.at(1) == 2);
    assert(buffer.at(2) == 3);

    // Test 3: pushing into a full buffer overwrites the oldest item
    buffer.push(4);
    assert(buffer.size() == 3);
    assert(buffer.at(0) == 2);
    assert(buffer.at(1) == 3);
    assert(buffer.at(2) == 4);

    // Test 4: pop removes and returns the oldest item
    assert(buffer.pop() == 2);
    assert(buffer.size() == 2);
    assert(buffer.at(0) == 3);
    assert(buffer.at(1) == 4);

    // Test 5: it keeps working while the oldest position wraps around the array many times
    for (int i = 5; i <= 100; ++i) {
        buffer.push(i);
    }
    assert(buffer.size() == 3);
    assert(buffer.at(0) == 98);
    assert(buffer.at(1) == 99);
    assert(buffer.at(2) == 100);

    // Test 6: popping everything gives the items oldest first and empties the buffer
    assert(buffer.pop() == 98);
    assert(buffer.pop() == 99);
    assert(buffer.pop() == 100);
    assert(buffer.empty());

    // Test 7: popping an empty buffer throws out_of_range
    bool caughtPop = false;
    try {
        buffer.pop();
    } catch (const out_of_range&) {
        caughtPop = true;
    }
    assert(caughtPop);

    // Test 8: at() past the newest item throws out_of_range
    buffer.push(7);
    bool caughtAt = false;
    try {
        buffer.at(1);
    } catch (const out_of_range&) {
        caughtAt = true;
    }
    assert(caughtAt);

    // Test 9: a buffer with capacity 0 is rejected
    bool caughtCapacity = false;
    try {
        RingBuffer<int> bad(0);
    } catch (const invalid_argument&) {
        caughtCapacity = true;
    }
    assert(caughtCapacity);

    // Test 10: it is a template, so it works with other types
    RingBuffer<string> words(2);
    words.push("a");
    words.push("b");
    words.push("c");
    assert(words.at(0) == "b");
    assert(words.at(1) == "c");

    cout << "All ring buffer tests passed" << endl;
    return 0;
}
