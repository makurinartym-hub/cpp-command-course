#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <functional>
#include <limits>
#include <memory>
#include <memory_resource>
#include <type_traits>

namespace course {

class Arena final : public std::pmr::memory_resource {
    void* do_allocate(std::size_t bytes, std::size_t alignment) override {
        void* start = storage_.data() + used_;
        std::size_t space = storage_.size() - used_;
        void* result = std::align(alignment, bytes, start, space);
        if (!result) {
            throw std::bad_alloc{};
        }
        used_ = storage_.size() - space + bytes;
        return result;
    }

    void do_deallocate(void*, std::size_t, std::size_t) override {}

    bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override {
        return this == &other;
    }

public:
    Arena() = default;
    Arena(const Arena&) = delete;
    Arena& operator=(const Arena&) = delete;

private:
    alignas(std::max_align_t) std::array<std::byte, 4096> storage_;
    std::size_t used_ = 0;
};

template<class T>
concept SimpleValue = std::is_trivially_copyable_v<T> && std::copy_constructible<T>;

template<SimpleValue T>
class Vector {
public:
    explicit Vector(Arena& arena) : allocator_(&arena) {}
    Vector(const Vector&) = delete;
    Vector& operator=(const Vector&) = delete;

    void pushBack(T value) {
        if (size_ == capacity_) {
            grow();
        }
        std::construct_at(data_ + size_, value);
        ++size_;
    }

    const T* data() const noexcept { return data_; }
    std::size_t size() const noexcept { return size_; }

private:
    void grow() {
        if (capacity_ > std::numeric_limits<std::size_t>::max() / 2) {
            throw std::bad_alloc{};
        }
        const std::size_t newCapacity = capacity_ == 0 ? 8 : capacity_ * 2;
        auto* newData = allocator_.allocate(newCapacity);
        if (size_ != 0) {
            std::uninitialized_copy_n(data_, size_, newData);
        }
        data_ = newData;
        capacity_ = newCapacity;
    }

    std::pmr::polymorphic_allocator<T> allocator_;
    T* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

template<SimpleValue T>
class List {
    struct Node {
        T value;
        Node* next;
    };

public:
    List() = default;
    List(const List&) = delete;
    List& operator=(const List&) = delete;

    void pushFront(Arena& arena, T value) {
        std::pmr::polymorphic_allocator<Node> allocator(&arena);
        head_ = std::construct_at(allocator.allocate(1), Node{value, head_});
    }

    template<std::predicate<const T&> Predicate>
    const T* find(Predicate matches) const {
        for (const auto* node = head_; node; node = node->next) {
            if (matches(node->value)) {
                return &node->value;
            }
        }
        return nullptr;
    }

private:
    Node* head_ = nullptr;
};

template<class K>
concept HashKey = SimpleValue<K> && std::equality_comparable<K> && requires(K key) {
    { std::hash<K>{}(key) } -> std::convertible_to<std::size_t>;
};

template<HashKey K, SimpleValue V>
class HashMap {
    struct Entry {
        K key;
        V value;
    };

public:
    bool insert(K key, V value) {
        if (find(key)) {
            return false;
        }
        buckets_[bucket(key)].pushFront(arena_, Entry{key, value});
        return true;
    }

    const V* find(K key) const {
        auto* entry = buckets_[bucket(key)].find(
            [key](const Entry& item) { return item.key == key; });
        if (entry) {
            return &entry->value;
        }
        return nullptr;
    }

private:
    std::size_t bucket(K key) const {
        return std::hash<K>{}(key) % buckets_.size();
    }

    Arena arena_;
    std::array<List<Entry>, 8> buckets_;
};

} // namespace course
