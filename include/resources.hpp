#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <utility>

namespace course {

template<class T>
class Unique {
public:
    explicit Unique(T* value = nullptr) noexcept : value_(value) {}
    ~Unique() { delete value_; }

    Unique(const Unique&) = delete;
    Unique& operator=(const Unique&) = delete;

    Unique(Unique&& other) noexcept : value_(std::exchange(other.value_, nullptr)) {}
    Unique& operator=(Unique&& other) noexcept {
        if (this != &other) {
            delete value_;
            value_ = std::exchange(other.value_, nullptr);
        }
        return *this;
    }

    T* operator->() const noexcept { return value_; }

private:
    T* value_;
};

} // namespace course
