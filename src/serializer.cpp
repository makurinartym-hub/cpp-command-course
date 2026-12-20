#include "serializer.hpp"
#include "containers.hpp"

#include <array>
#include <bit>
#include <fstream>
#include <span>
#include <type_traits>

namespace course {
namespace {

using Byte = std::uint8_t;
using Bytes = Vector<Byte>;

constexpr std::size_t headerSize = 13;
constexpr std::size_t maxBodySize = 9;
constexpr std::uint32_t magic = 0x38444D43; // CMD8 in little-endian order
constexpr Byte version = 1;

enum Kind : Byte { move = 1, attack = 2, change = 3 };

struct Header {
    std::uint32_t size;
    std::uint32_t checksum;
};

constexpr std::uint32_t readU32(std::span<const Byte> bytes, std::size_t offset) {
    std::uint32_t result = 0;
    for (unsigned i = 0; i < 4; ++i) {
        result |= static_cast<std::uint32_t>(bytes[offset + i]) << (i * 8);
    }
    return result;
}

void writeU32(Bytes& bytes, std::uint32_t value) {
    for (unsigned i = 0; i < 4; ++i) {
        bytes.pushBack(static_cast<Byte>(value >> (i * 8)));
    }
}

constexpr std::optional<Header> parseHeader(std::span<const Byte> bytes) {
    if (bytes.size() < headerSize || readU32(bytes, 0) != magic || bytes[4] != version) {
        return std::nullopt;
    }
    return Header{readU32(bytes, 5), readU32(bytes, 9)};
}

constexpr std::uint32_t crc32(std::span<const Byte> bytes) {
    std::uint32_t crc = 0xFFFFFFFFu;
    for (Byte byte : bytes) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            if (crc & 1u) {
                crc = (crc >> 1) ^ 0xEDB88320u;
            } else {
                crc >>= 1;
            }
        }
    }
    return ~crc;
}

consteval bool headerExample() {
    std::array<Byte, headerSize> bytes{'C', 'M', 'D', '8', 1, 5};
    auto header = parseHeader(bytes);
    if (!header || header->size != 5) {
        return false;
    }
    bytes[4] = 2;
    if (parseHeader(bytes)) {
        return false;
    }
    bytes[4] = 1;
    bytes[0] = 'X';
    return !parseHeader(bytes);
}

static_assert(headerExample());
static_assert(crc32(std::array<Byte, 9>{'1','2','3','4','5','6','7','8','9'}) == 0xCBF43926u);

void writeBody(Bytes& bytes, const Action& action) {
    std::visit([&bytes](const auto& data) {
        using Type = std::decay_t<decltype(data)>;
        if constexpr (std::same_as<Type, Move>) {
            bytes.pushBack(Kind::move);
            writeU32(bytes, std::bit_cast<std::uint32_t>(data.x));
            writeU32(bytes, std::bit_cast<std::uint32_t>(data.y));
        } else if constexpr (std::same_as<Type, Attack>) {
            bytes.pushBack(Kind::attack);
            writeU32(bytes, std::bit_cast<std::uint32_t>(data.damage));
        } else {
            bytes.pushBack(Kind::change);
            bytes.pushBack(static_cast<Byte>(data.parameter));
            writeU32(bytes, std::bit_cast<std::uint32_t>(data.value));
        }
    }, action);
}

Action readBody(std::span<const Byte> body) {
    auto readInt = [body](std::size_t offset) {
        return std::bit_cast<std::int32_t>(readU32(body, offset));
    };
    switch (body[0]) {
        case Kind::move: return Move{readInt(1), readInt(5)};
        case Kind::attack: return Attack{readInt(1)};
        default: return ChangeParam{static_cast<Parameter>(body[1]), readInt(2)};
    }
}

} // namespace

class Serializer::Impl {
public:
    Impl() {
        sizes.insert(Kind::move, 9);
        sizes.insert(Kind::attack, 5);
        sizes.insert(Kind::change, 6);
    }

    HashMap<Byte, std::size_t> sizes;
};

Serializer::Serializer() : impl_(new Impl) {}
Serializer::~Serializer() = default;

std::expected<void, std::string_view> Serializer::save(
    const std::filesystem::path& path, const Action& action) const {
    if (!valid(action)) {
        return std::unexpected("Invalid command parameters");
    }

    Arena arena;
    Bytes body(arena);
    writeBody(body, action);

    Bytes header(arena);
    writeU32(header, magic);
    header.pushBack(version);
    writeU32(header, static_cast<std::uint32_t>(body.size()));
    writeU32(header, crc32({body.data(), body.size()}));

    std::ofstream file(path, std::ios::binary);
    if (!file) {
        return std::unexpected("Cannot open file for writing");
    }
    file.write(reinterpret_cast<const char*>(header.data()),
               static_cast<std::streamsize>(header.size()));
    file.write(reinterpret_cast<const char*>(body.data()),
               static_cast<std::streamsize>(body.size()));
    file.close();
    if (!file) {
        return std::unexpected("Could not write command file");
    }
    return {};
}

std::expected<Action, std::string_view> Serializer::load(
    const std::filesystem::path& path) const {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        return std::unexpected("Cannot open command file");
    }

    std::array<Byte, headerSize> headerBytes{};
    file.read(reinterpret_cast<char*>(headerBytes.data()), headerBytes.size());
    auto header = parseHeader(headerBytes);
    if (!file || !header || header->size == 0 || header->size > maxBodySize) {
        return std::unexpected("Invalid command header");
    }

    std::array<Byte, maxBodySize> bodyBytes{};
    file.read(reinterpret_cast<char*>(bodyBytes.data()), header->size);
    if (!file || file.peek() != std::char_traits<char>::eof() || file.bad()) {
        return std::unexpected("Incorrect file size");
    }
    const std::span<const Byte> body(bodyBytes.data(), header->size);
    if (crc32(body) != header->checksum) {
        return std::unexpected("CRC32 mismatch");
    }

    const auto* size = impl_->sizes.find(body[0]);
    if (!size || *size != body.size()) {
        return std::unexpected("Unknown command type or incorrect body size");
    }
    auto action = readBody(body);
    if (!valid(action)) {
        return std::unexpected("Invalid command parameters");
    }
    return action;
}

} // namespace course
