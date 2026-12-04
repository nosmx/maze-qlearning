// test for hashtable

#include <array>
#include <cassert>
#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>

#include "HashTable.h"
#include "Pos.h"

using namespace std;

// A deliberately terrible hash: every key goes in the same bucket,
// so every insert is a collision and the table must rely on its linked list.
struct ZeroHash {
    size_t operator()(int) const { return 0; }
};

int main() {
    // Test 1: a new table is empty
    HashTable<int, string> table;
    assert(table.size() == 0);
    assert(table.bucketCount() == 8);
    assert(table.find(1) == nullptr);

    // Test 2: inserted keys can be found, missing keys can't
    table.insert(1, "one");
    table.insert(2, "two");
    assert(table.size() == 2);
    assert(table.find(1) != nullptr);
    assert(*table.find(1) == "one");
    assert(*table.find(2) == "two");
    assert(table.find(3) == nullptr);

    // Test 3: inserting an existing key replaces its value
    table.insert(1, "uno");
    assert(table.size() == 2);
    assert(*table.find(1) == "uno");

    // Test 4: operator[] on a missing key inserts a zero value and returns a reference to it
    HashTable<int, int> counts;
    assert(counts[100] == 0);
    assert(counts.size() == 1);
    counts[100] += 5;
    assert(*counts.find(100) == 5);

    // Test 5: collisions: every key is in the same bucket, but all are still found
    HashTable<int, int, ZeroHash> collide;
    for (int k = 0; k < 50; ++k) {
        collide.insert(k, -k);
    }
    for (int k = 0; k < 50; ++k) {
        assert(collide.find(k) != nullptr);
        assert(*collide.find(k) == -k);
    }
    assert(collide.find(50) == nullptr);

    // Test 6: resize: 6 entries in 8 buckets (0.75) stays at 8,
    // the 7th entry (7/8 > 0.75) doubles it to 16
    HashTable<int, int> grow;
    for (int k = 0; k < 6; ++k) {
        grow.insert(k, k * 10);
    }
    assert(grow.bucketCount() == 8);
    grow.insert(6, 60);
    assert(grow.bucketCount() == 16);
    for (int k = 0; k < 7; ++k) {
        assert(*grow.find(k) == k * 10);
    }

    // Test 7: a reference from operator[] stays valid after the table resizes
    int& ref = grow[100];
    for (int k = 200; k < 1200; ++k) {
        grow.insert(k, k);
    }
    assert(grow.bucketCount() > 16);
    ref = 5;
    assert(*grow.find(100) == 5);

    // Test 8: Pos keys with PosHash and array values, like the Q-table
    HashTable<Pos, array<double, 4>, PosHash> qtable;
    qtable[Pos{1, 1}][2] = -3.5;
    const array<double, 4>* q = qtable.find(Pos{1, 1});
    assert(q != nullptr);
    assert((*q)[0] == 0.0);
    assert((*q)[1] == 0.0);
    assert((*q)[2] == -3.5);
    assert((*q)[3] == 0.0);
    assert(qtable.find(Pos{1, 2}) == nullptr);

    // Test 9: a table with 0 buckets is rejected
    bool caught = false;
    try {
        HashTable<int, int> bad(0);
    } catch (const invalid_argument&) {
        caught = true;
    }
    assert(caught);

    cout << "All hash table tests passed" << endl;
    return 0;
}
