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

template<class T>
class Shared {
    struct Control {
        explicit Control(std::unique_ptr<T> value) : object(std::move(value)) {}
        std::unique_ptr<T> object;
        std::atomic<std::size_t> count{1};
    };

public:
    explicit Shared(std::unique_ptr<T> value)
        : control_(new Control(std::move(value))) {}

    Shared(const Shared& other) noexcept : control_(other.control_) {
        ++control_->count;
    }

    Shared& operator=(const Shared& other) noexcept {
        if (this != &other) {
            Shared copy(other);
            std::swap(control_, copy.control_);
        }
        return *this;
    }

    ~Shared() {
        if (--control_->count == 0) {
            delete control_;
        }
    }

    T* operator->() const noexcept { return control_->object.get(); }

private:
    Control* control_;
};

} // namespace course
