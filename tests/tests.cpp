#define CATCH_CONFIG_MAIN
#define CATCH_CONFIG_NO_POSIX_SIGNALS
#include <catch2/catch.hpp>

#include "containers.hpp"
#include "serializer.hpp"

#include <filesystem>
#include <fstream>
#include <limits>
#include <thread>

using namespace course;

namespace {

struct TestFile {
    std::filesystem::path path = "command-test.bin";

    ~TestFile() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }
};

void replaceByte(const std::filesystem::path& path, std::streamoff offset, char value) {
    std::fstream file(path, std::ios::binary | std::ios::in | std::ios::out);
    REQUIRE(file.is_open());
    file.seekp(offset);
    file.put(value);
    file.close();
    REQUIRE(file.good());
}

} // namespace

TEST_CASE("all commands undo and redo") {
    History history;
    CHECK_FALSE(history.undo());
    CHECK_FALSE(history.redo());
    REQUIRE(history.execute(makeCommand(Move{3, -2})));
    REQUIRE(history.execute(makeCommand(Attack{30})));
    REQUIRE(history.execute(makeCommand(ChangeParam{Parameter::power, 25})));
    const auto applied = history.snapshot();

    REQUIRE(history.undo());
    CHECK(history.snapshot().power == 10);
    REQUIRE(history.undo());
    CHECK(history.snapshot().targetHealth == 100);
    REQUIRE(history.undo());
    CHECK(history.snapshot() == State{});

    REQUIRE(history.redo());
    REQUIRE(history.redo());
    REQUIRE(history.redo());
    CHECK(history.snapshot() == applied);
    CHECK_FALSE(history.redo());
}

TEST_CASE("new command clears redo and invalid command preserves it") {
    History history;
    REQUIRE(history.execute(makeCommand(Attack{30})));
    REQUIRE(history.undo());
    CHECK_FALSE(history.execute(makeCommand(Attack{-1})));
    REQUIRE(history.redo());
    CHECK(history.snapshot().targetHealth == 70);
    REQUIRE(history.undo());
    REQUIRE(history.execute(makeCommand(Attack{100})));
    CHECK_FALSE(history.redo());
    CHECK(history.snapshot().targetHealth == 0);
    REQUIRE(history.execute(makeCommand(Attack{10})));
    REQUIRE(history.undo());
    CHECK(history.snapshot().targetHealth == 0);
}

TEST_CASE("history drops the oldest command and supports a zero limit") {
    History history(2);
    for (int x = 1; x <= 3; ++x) {
        REQUIRE(history.execute(makeCommand(Move{x, 0})));
    }
    REQUIRE(history.undo());
    REQUIRE(history.undo());
    CHECK_FALSE(history.undo());
    CHECK(history.snapshot().x == 1);
    CHECK_FALSE(history.lastAction().has_value());

    History disabled(0);
    REQUIRE(disabled.execute(makeCommand(Move{1, 0})));
    CHECK_FALSE(disabled.undo());
    CHECK(disabled.snapshot().x == 1);
}

TEST_CASE("saving and loading all commands preserves their effect") {
    TestFile file;
    Serializer serializer;
    const Action examples[] = {
        Move{std::numeric_limits<std::int32_t>::min(), -2},
        Attack{30},
        ChangeParam{Parameter::power, 25},
        ChangeParam{Parameter::health, 45},
    };

    for (const auto& action : examples) {
        REQUIRE(serializer.save(file.path, action).has_value());
        const auto loaded = serializer.load(file.path);
        REQUIRE(loaded.has_value());

        History original;
        History restored;
        REQUIRE(original.execute(makeCommand(action)));
        REQUIRE(restored.execute(makeCommand(*loaded)));
        CHECK(restored.snapshot() == original.snapshot());
        REQUIRE(restored.undo());
        CHECK(restored.snapshot() == State{});
        REQUIRE(restored.redo());
        CHECK(restored.snapshot() == original.snapshot());
    }
}

TEST_CASE("loading rejects invalid files and invalid values") {
    TestFile file;
    Serializer serializer;

    SECTION("wrong magic") {
        REQUIRE(serializer.save(file.path, Attack{30}).has_value());
        replaceByte(file.path, 0, 'X');
        const auto result = serializer.load(file.path);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error() == "Invalid command header");
    }
    SECTION("unsupported version") {
        REQUIRE(serializer.save(file.path, Attack{30}).has_value());
        replaceByte(file.path, 4, 2);
        const auto result = serializer.load(file.path);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error() == "Invalid command header");
    }
    SECTION("bad CRC") {
        REQUIRE(serializer.save(file.path, Attack{30}).has_value());
        replaceByte(file.path, 14, 31);
        const auto result = serializer.load(file.path);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error() == "CRC32 mismatch");
    }
    SECTION("truncated file") {
        REQUIRE(serializer.save(file.path, Attack{30}).has_value());
        std::filesystem::resize_file(file.path, 14);
        const auto result = serializer.load(file.path);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error() == "Incorrect file size");
    }
    SECTION("trailing byte") {
        REQUIRE(serializer.save(file.path, Attack{30}).has_value());
        std::ofstream(file.path, std::ios::binary | std::ios::app).put('x');
        const auto result = serializer.load(file.path);
        REQUIRE_FALSE(result.has_value());
        CHECK(result.error() == "Incorrect file size");
    }
    SECTION("invalid value on save") {
        CHECK_FALSE(serializer.save(file.path, Attack{-1}).has_value());
    }
}

TEST_CASE("multiple workers use the same history") {
    const Shared<History> history(std::make_unique<History>());
    auto attack = [history] {
        for (int i = 0; i < 20; ++i) {
            history->execute(makeCommand(Attack{1}));
        }
    };
    {
        std::jthread first(attack);
        std::jthread second(attack);
    }
    CHECK(history->snapshot().targetHealth == 60);
    for (int i = 0; i < 40; ++i) {
        REQUIRE(history->undo());
    }
    CHECK(history->snapshot() == State{});
}

TEST_CASE("arena, chain collisions and smart pointer ownership") {
    Arena arena;
    Vector<int> values(arena);
    for (int i = 0; i < 40; ++i) {
        values.pushBack(i);
    }
    CHECK(values.size() == 40);
    CHECK(values.data()[39] == 39);
    CHECK_THROWS_AS(static_cast<void>(arena.allocate(4096)), std::bad_alloc);

    HashMap<int, int> entries;
    for (int i = 0; i < 9; ++i) {
        REQUIRE(entries.insert(i, 2 * i));
    }
    CHECK_FALSE(entries.insert(0, 123));
    for (int i = 0; i < 9; ++i) {
        REQUIRE(entries.find(i) != nullptr);
        CHECK(*entries.find(i) == 2 * i);
    }

    struct Counted {
        int* deaths;
        ~Counted() { ++*deaths; }
    };
    int deaths = 0;
    {
        Unique<Counted> first(new Counted{&deaths});
        Unique<Counted> moved(std::move(first));
        CHECK(deaths == 0);
        Shared<Counted> shared(std::unique_ptr<Counted>(new Counted{&deaths}));
        {
            auto copy = shared;
            CHECK(copy->deaths == &deaths);
        }
        CHECK(deaths == 0);
    }
    CHECK(deaths == 2);
}
