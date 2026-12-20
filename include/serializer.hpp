#pragma once

#include "commands.hpp"
#include "resources.hpp"

#include <expected>
#include <filesystem>
#include <string_view>

namespace course {

class Serializer {
public:
    Serializer();
    ~Serializer();

    std::expected<void, std::string_view> save(
        const std::filesystem::path& path, const Action& action) const;
    std::expected<Action, std::string_view> load(
        const std::filesystem::path& path) const;

private:
    class Impl;
    Unique<Impl> impl_;
};

} // namespace course
