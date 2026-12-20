#include "serializer.hpp"

#include <cstdlib>
#include <exception>
#include <filesystem>
#include <iostream>
#include <thread>
#include <tuple>

namespace {

using namespace course;

void printState(std::string_view label, const State& state) {
    std::cout << label
              << " | position (" << state.x << ", " << state.y << ")"
              << " | player HP " << state.health
              << " | power " << state.power
              << " | target HP " << state.targetHealth << '\n';
}

bool replay(const Serializer& serializer, const std::filesystem::path& path) {
    const auto action = serializer.load(path);
    if (!action) {
        std::cerr << action.error() << '\n';
        return false;
    }

    History history;
    if (!history.execute(makeCommand(*action))) {
        return false;
    }
    printState("Loaded command on a fresh state", history.snapshot());
    return true;
}

void showThreads() {
    const course::Shared<History> history(std::make_unique<History>());
    const auto settings = std::make_shared<const std::tuple<int, int>>(10, 2);
    auto attack = [history, settings] {
        const auto [count, damage] = *settings;
        for (int i = 0; i < count; ++i) {
            history->execute(makeCommand<AttackCommand>(Attack{damage}));
        }
    };
    {
        std::jthread first(attack);
        std::jthread second(attack);
    }
    printState("After two threads (20 attacks)", history->snapshot());
}

bool runDemo(const Serializer& serializer) {
    History history;
    const auto path = std::filesystem::path("attack.bin");

    printState("Initial state", history.snapshot());
    history.execute(makeCommand<MoveCommand>(Move{3, -2}));
    printState("Move", history.snapshot());
    history.execute(makeCommand<ChangeParamCommand>(ChangeParam{Parameter::power, 25}));
    printState("Change power", history.snapshot());
    history.execute(makeCommand<AttackCommand>(Attack{30}));
    printState("Attack", history.snapshot());

    history.undo();
    printState("Undo", history.snapshot());
    history.redo();
    printState("Redo", history.snapshot());

    const auto action = history.lastAction();
    if (!action) {
        return false;
    }
    if (const auto saved = serializer.save(path, *action); !saved) {
        std::cerr << saved.error() << '\n';
        return false;
    }
    std::cout << "Saved attack.bin\n";
    if (!replay(serializer, path)) {
        return false;
    }
    showThreads();
    return true;
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        const course::Serializer serializer;
        if (argc == 1) {
            return runDemo(serializer) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        if (argc == 3 && std::string_view(argv[1]) == "replay") {
            return replay(serializer, argv[2]) ? EXIT_SUCCESS : EXIT_FAILURE;
        }
        std::cerr << "Usage: command_demo [replay FILE]\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
    }
    return EXIT_FAILURE;
}
