#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>
#include <variant>

namespace course {

enum class Parameter : std::uint8_t { health = 1, power = 2 };

struct Move { std::int32_t x, y; };
struct Attack { std::int32_t damage; };
struct ChangeParam { Parameter parameter; std::int32_t value; };

using Action = std::variant<Move, Attack, ChangeParam>;

struct State {
    std::int32_t x = 0;
    std::int32_t y = 0;
    std::int32_t health = 100;
    std::int32_t power = 10;
    std::int32_t targetHealth = 100;
    bool operator==(const State&) const = default;
};

bool valid(const Action& action) noexcept;

class Command {
public:
    virtual ~Command() = default;
    virtual void execute(State& state) noexcept = 0;
    virtual void undo(State& state) noexcept = 0;
    virtual Action action() const noexcept = 0;
};

class MoveCommand final : public Command {
public:
    explicit MoveCommand(Move move) : move_(move) {}
    void execute(State& state) noexcept override;
    void undo(State& state) noexcept override;
    Action action() const noexcept override { return move_; }
private:
    Move move_;
    Move before_{};
};

class AttackCommand final : public Command {
public:
    explicit AttackCommand(Attack attack) : attack_(attack) {}
    void execute(State& state) noexcept override;
    void undo(State& state) noexcept override;
    Action action() const noexcept override { return attack_; }
private:
    Attack attack_;
    std::int32_t before_ = 0;
};

class ChangeParamCommand final : public Command {
public:
    explicit ChangeParamCommand(ChangeParam change) : change_(change) {}
    void execute(State& state) noexcept override;
    void undo(State& state) noexcept override;
    Action action() const noexcept override { return change_; }
private:
    ChangeParam change_;
    std::int32_t before_ = 0;
};

template<class T>
concept CommandType = std::derived_from<T, Command> && !std::same_as<T, Command>;

template<CommandType T, class... Args>
requires std::constructible_from<T, Args...>
std::unique_ptr<Command> makeCommand(Args&&... args) {
    return std::make_unique<T>(std::forward<Args>(args)...);
}

std::unique_ptr<Command> makeCommand(const Action& action);

class History {
public:
    explicit History(std::size_t limit = 1000) : limit_(limit) {}
    bool execute(std::unique_ptr<Command> command);
    bool undo();
    bool redo();
    State snapshot() const;
    std::optional<Action> lastAction() const;

private:
    mutable std::mutex mutex_;
    State state_;
    std::deque<std::unique_ptr<Command>> commands_;
    std::size_t applied_ = 0;
    std::size_t limit_;
};

} // namespace course
