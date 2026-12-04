// RingBuffer<T>: a fixed-capacity first-in, first-out queue stored in a circular array.
// When the buffer is full, push() overwrites the oldest item.
// Used by the agent as its experience-replay memory of recent transitions.

#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

template <typename T>
class RingBuffer {
public:
    // creates an empty buffer that can hold up to capacity items
    explicit RingBuffer(std::size_t capacity) : data_(capacity) {
        if (capacity == 0) {
            throw std::invalid_argument("RingBuffer needs a capacity of at least 1");
        }
    }

    // adds item at the back; if the buffer is full, the oldest item is overwritten
    void push(const T& item) {
        data_[(head_ + size_) % data_.size()] = item;
        if (size_ < data_.size()) {
            ++size_;
        } else {
            head_ = (head_ + 1) % data_.size();   // the oldest item was just overwritten
        }
    }

    // removes and returns the oldest item
    T pop() {
        if (size_ == 0) {
            throw std::out_of_range("pop from an empty RingBuffer");
        }
        T item = data_[head_];
        head_ = (head_ + 1) % data_.size();
        --size_;
        return item;
    }

    // the i-th oldest item (0 is the oldest)
    const T& at(std::size_t i) const {
        if (i >= size_) {
            throw std::out_of_range("RingBuffer index out of range");
        }
        return data_[(head_ + i) % data_.size()];
    }

    std::size_t size() const { return size_; }
    std::size_t capacity() const { return data_.size(); }
    bool empty() const { return size_ == 0; }
    bool full() const { return size_ == data_.size(); }

private:
    std::vector<T> data_;
    std::size_t head_ = 0;   // index of the oldest item
    std::size_t size_ = 0;   // number of items stored
};
