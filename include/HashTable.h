// HashTable<K, V, Hash>: a hash table that uses separate chaining.
// Each bucket is a singly linked list of nodes. When the load factor
// (entries / buckets) goes above 0.75, the number of buckets doubles.
// Used as the agent's Q-table: HashTable<Pos, std::array<double, 4>, PosHash>.

#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <vector>

template <typename K, typename V, typename Hash = std::hash<K>>
class HashTable {
public:
    // creates an empty table with the given number of buckets
    explicit HashTable(std::size_t bucketCount = 8) : buckets_(bucketCount, nullptr) {
        if (bucketCount == 0) {
            throw std::invalid_argument("HashTable needs at least one bucket");
        }
    }

    // deletes every node in every bucket
    ~HashTable() {
        for (Node* head : buckets_) {
            Node* node = head;
            while (node != nullptr) {
                Node* next = node->next;
                delete node;
                node = next;
            }
        }
    }

    // copying is disabled: a copy would share the same nodes, and both tables would delete them
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    // adds key with value, or replaces the value if key is already in the table
    void insert(const K& key, const V& value) {
        (*this)[key] = value;
    }

    // returns a pointer to key's value, or nullptr if key is not in the table
    const V* find(const K& key) const {
        for (Node* node = buckets_[indexFor(key)]; node != nullptr; node = node->next) {
            if (node->key == key) {
                return &node->value;
            }
        }
        return nullptr;
    }

    // returns a reference to key's value, inserting V{} first if key is missing
    V& operator[](const K& key) {
        std::size_t i = indexFor(key);
        for (Node* node = buckets_[i]; node != nullptr; node = node->next) {
            if (node->key == key) {
                return node->value;
            }
        }

        Node* node = new Node{key, V{}, buckets_[i]};
        buckets_[i] = node;
        ++size_;

        // load factor above 0.75: double the number of buckets
        if (static_cast<double>(size_) / buckets_.size() > 0.75) {
            resize(buckets_.size() * 2);
        }
        return node->value;
    }

    std::size_t size() const { return size_; }
    std::size_t bucketCount() const { return buckets_.size(); }

private:
    struct Node {
        K key;
        V value;
        Node* next;
    };

    std::vector<Node*> buckets_;
    std::size_t size_ = 0;
    Hash hasher_;

    // which bucket key belongs in
    std::size_t indexFor(const K& key) const {
        return hasher_(key) % buckets_.size();
    }

    // moves every node into a new vector of newCount buckets.
    // Nodes are relinked, not copied, so references to their values stay valid.
    void resize(std::size_t newCount) {
        std::vector<Node*> newBuckets(newCount, nullptr);
        for (Node* head : buckets_) {
            Node* node = head;
            while (node != nullptr) {
                Node* next = node->next;
                std::size_t i = hasher_(node->key) % newCount;
                node->next = newBuckets[i];
                newBuckets[i] = node;
                node = next;
            }
        }
        buckets_.swap(newBuckets);
    }
};
