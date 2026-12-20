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

} // namespace course
