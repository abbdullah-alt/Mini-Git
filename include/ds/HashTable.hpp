#ifndef MINIGIT_DS_HASHTABLE_HPP
#define MINIGIT_DS_HASHTABLE_HPP

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace minigit {

/**
 * Custom Hash Function functor.
 * Uses 64-bit FNV-1a for std::string keys and falls back to std::hash for other types.
 */
template <typename K>
struct Hasher {
    std::size_t operator()(const K& key) const {
        return std::hash<K>{}(key);
    }
};

template <>
struct Hasher<std::string> {
    std::size_t operator()(const std::string& key) const {
        // 64-bit FNV-1a hash: fast, deterministic, well-distributed for file paths and hex hashes
        std::uint64_t hash = 14695981039346656037ULL;
        for (unsigned char c : key) {
            hash ^= static_cast<std::uint64_t>(c);
            hash *= 1099511628211ULL;
        }
        return static_cast<std::size_t>(hash);
    }
};

/**
 * Custom Hash Table implemented from scratch using Separate Chaining (linked-list buckets)
 * with automatic dynamic resizing (rehashing) when load factor exceeds 0.75.
 *
 * Average Time Complexity:
 *   - insert / get / contains / remove: O(1) amortized
 *   - rehash: O(N) (occurs rarely as capacity doubles)
 */
template <typename K, typename V>
class HashTable {
private:
    struct Node {
        K key;
        V value;
        Node* next;

        Node(const K& k, const V& v, Node* n = nullptr)
            : key(k), value(v), next(n) {}
    };

    Node** buckets_;
    std::size_t capacity_;
    std::size_t count_;
    Hasher<K> hasher_;

    static constexpr double MAX_LOAD_FACTOR = 0.75;
    static constexpr std::size_t DEFAULT_CAPACITY = 16;

    std::size_t bucketIndex(const K& key, std::size_t cap) const {
        return hasher_(key) % cap;
    }

    void rehash(std::size_t newCapacity) {
        Node** newBuckets = new Node*[newCapacity]();
        for (std::size_t i = 0; i < capacity_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                Node* nextNode = curr->next;
                std::size_t newIdx = bucketIndex(curr->key, newCapacity);
                curr->next = newBuckets[newIdx];
                newBuckets[newIdx] = curr;
                curr = nextNode;
            }
        }
        delete[] buckets_;
        buckets_ = newBuckets;
        capacity_ = newCapacity;
    }

    void copyFrom(const HashTable& other) {
        capacity_ = other.capacity_;
        count_ = 0;
        buckets_ = new Node*[capacity_]();
        for (std::size_t i = 0; i < other.capacity_; ++i) {
            Node* curr = other.buckets_[i];
            while (curr != nullptr) {
                insert(curr->key, curr->value);
                curr = curr->next;
            }
        }
    }

public:
    explicit HashTable(std::size_t initialCapacity = DEFAULT_CAPACITY)
        : capacity_(initialCapacity > 0 ? initialCapacity : DEFAULT_CAPACITY),
          count_(0) {
        buckets_ = new Node*[capacity_]();
    }

    ~HashTable() {
        clear();
        delete[] buckets_;
    }

    HashTable(const HashTable& other) : buckets_(nullptr), capacity_(0), count_(0) {
        copyFrom(other);
    }

    HashTable& operator=(const HashTable& other) {
        if (this != &other) {
            clear();
            delete[] buckets_;
            copyFrom(other);
        }
        return *this;
    }

    HashTable(HashTable&& other) noexcept
        : buckets_(other.buckets_), capacity_(other.capacity_), count_(other.count_) {
        other.buckets_ = new Node*[DEFAULT_CAPACITY]();
        other.capacity_ = DEFAULT_CAPACITY;
        other.count_ = 0;
    }

    HashTable& operator=(HashTable&& other) noexcept {
        if (this != &other) {
            clear();
            delete[] buckets_;
            buckets_ = other.buckets_;
            capacity_ = other.capacity_;
            count_ = other.count_;
            other.buckets_ = new Node*[DEFAULT_CAPACITY]();
            other.capacity_ = DEFAULT_CAPACITY;
            other.count_ = 0;
        }
        return *this;
    }

    /** Inserts a new key-value pair or updates the value if key already exists. */
    void insert(const K& key, const V& value) {
        if (static_cast<double>(count_ + 1) / static_cast<double>(capacity_) > MAX_LOAD_FACTOR) {
            rehash(capacity_ * 2);
        }
        std::size_t idx = bucketIndex(key, capacity_);
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                curr->value = value;
                return;
            }
            curr = curr->next;
        }
        buckets_[idx] = new Node(key, value, buckets_[idx]);
        ++count_;
    }

    /** Returns pointer to value if found, or nullptr otherwise. */
    V* get(const K& key) {
        std::size_t idx = bucketIndex(key, capacity_);
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                return &(curr->value);
            }
            curr = curr->next;
        }
        return nullptr;
    }

    const V* get(const K& key) const {
        std::size_t idx = bucketIndex(key, capacity_);
        Node* curr = buckets_[idx];
        while (curr != nullptr) {
            if (curr->key == key) {
                return &(curr->value);
            }
            curr = curr->next;
        }
        return nullptr;
    }

    V getOrDefault(const K& key, const V& defaultValue) const {
        const V* val = get(key);
        return val ? *val : defaultValue;
    }

    bool contains(const K& key) const {
        return get(key) != nullptr;
    }

    /** Removes key if present. Returns true if an entry was erased. */
    bool remove(const K& key) {
        std::size_t idx = bucketIndex(key, capacity_);
        Node* curr = buckets_[idx];
        Node* prev = nullptr;
        while (curr != nullptr) {
            if (curr->key == key) {
                if (prev == nullptr) {
                    buckets_[idx] = curr->next;
                } else {
                    prev->next = curr->next;
                }
                delete curr;
                --count_;
                return true;
            }
            prev = curr;
            curr = curr->next;
        }
        return false;
    }

    void clear() {
        for (std::size_t i = 0; i < capacity_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                Node* nextNode = curr->next;
                delete curr;
                curr = nextNode;
            }
            buckets_[i] = nullptr;
        }
        count_ = 0;
    }

    std::size_t size() const { return count_; }
    bool empty() const { return count_ == 0; }
    std::size_t bucketCount() const { return capacity_; }
    double loadFactor() const {
        return static_cast<double>(count_) / static_cast<double>(capacity_);
    }

    std::vector<K> keys() const {
        std::vector<K> result;
        result.reserve(count_);
        for (std::size_t i = 0; i < capacity_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                result.push_back(curr->key);
                curr = curr->next;
            }
        }
        return result;
    }

    std::vector<std::pair<K, V>> entries() const {
        std::vector<std::pair<K, V>> result;
        result.reserve(count_);
        for (std::size_t i = 0; i < capacity_; ++i) {
            Node* curr = buckets_[i];
            while (curr != nullptr) {
                result.emplace_back(curr->key, curr->value);
                curr = curr->next;
            }
        }
        return result;
    }
};

} // namespace minigit

#endif // MINIGIT_DS_HASHTABLE_HPP
