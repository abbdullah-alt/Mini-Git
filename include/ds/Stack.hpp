#ifndef MINIGIT_DS_STACK_HPP
#define MINIGIT_DS_STACK_HPP

#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

namespace minigit {

/**
 * Custom singly-linked LIFO Stack<T> data structure.
 * Used by MiniGit's stash subsystem (.mygit/stash) to push and pop
 * working-tree snapshots in O(1) time.
 */
template <typename T>
class Stack {
private:
    struct Node {
        T value;
        Node* next;

        Node(const T& v, Node* n) : value(v), next(n) {}
        Node(T&& v, Node* n) : value(std::move(v)), next(n) {}
    };

    Node* top_ = nullptr;
    std::size_t size_ = 0;

public:
    Stack() = default;

    ~Stack() {
        clear();
    }

    Stack(const Stack& other) {
        auto items = other.toVectorBottomUp();
        for (const auto& item : items) {
            push(item);
        }
    }

    Stack& operator=(const Stack& other) {
        if (this != &other) {
            clear();
            auto items = other.toVectorBottomUp();
            for (const auto& item : items) {
                push(item);
            }
        }
        return *this;
    }

    Stack(Stack&& other) noexcept : top_(other.top_), size_(other.size_) {
        other.top_ = nullptr;
        other.size_ = 0;
    }

    Stack& operator=(Stack&& other) noexcept {
        if (this != &other) {
            clear();
            top_ = other.top_;
            size_ = other.size_;
            other.top_ = nullptr;
            other.size_ = 0;
        }
        return *this;
    }

    /** O(1) push onto top of stack. */
    void push(const T& value) {
        top_ = new Node(value, top_);
        ++size_;
    }

    /** O(1) move-push onto top of stack. */
    void push(T&& value) {
        top_ = new Node(std::move(value), top_);
        ++size_;
    }

    /** O(1) pop and return top element. */
    T pop() {
        if (empty()) {
            throw std::out_of_range("Stack underflow: cannot pop from empty Stack.");
        }
        Node* node = top_;
        T result = std::move(node->value);
        top_ = node->next;
        delete node;
        --size_;
        return result;
    }

    const T& top() const {
        if (empty()) {
            throw std::out_of_range("Stack is empty.");
        }
        return top_->value;
    }

    bool empty() const { return size_ == 0; }
    std::size_t size() const { return size_; }

    void clear() {
        while (top_ != nullptr) {
            Node* next = top_->next;
            delete top_;
            top_ = next;
        }
        size_ = 0;
    }

    /** Returns elements ordered from top (most recent) to bottom. */
    std::vector<T> toVectorTopDown() const {
        std::vector<T> out;
        out.reserve(size_);
        for (Node* curr = top_; curr != nullptr; curr = curr->next) {
            out.push_back(curr->value);
        }
        return out;
    }

    /** Returns elements ordered from bottom (oldest) to top. */
    std::vector<T> toVectorBottomUp() const {
        auto out = toVectorTopDown();
        for (std::size_t i = 0, j = out.size(); i + 1 < j; ++i, --j) {
            std::swap(out[i], out[j - 1]);
        }
        return out;
    }
};

} // namespace minigit

#endif // MINIGIT_DS_STACK_HPP
