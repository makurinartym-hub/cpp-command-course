#include "commands.hpp"

#include <algorithm>
#include <iterator>
#include <type_traits>

namespace course {

bool valid(const Action& action) noexcept {
    return std::visit([](const auto& data) {
        using Type = std::decay_t<decltype(data)>;
        if constexpr (std::same_as<Type, Move>) {
            return true;
        } else if constexpr (std::same_as<Type, Attack>) {
            return data.damage >= 1 && data.damage <= 100;
        } else {
            return (data.parameter == Parameter::health || data.parameter == Parameter::power)
                && data.value >= 0 && data.value <= 100;
        }
    }, action);
}

void MoveCommand::execute(State& state) noexcept {
    before_ = {state.x, state.y};
    state.x = move_.x;
    state.y = move_.y;
}

void MoveCommand::undo(State& state) noexcept {
    state.x = before_.x;
    state.y = before_.y;
}

void AttackCommand::execute(State& state) noexcept {
    before_ = state.targetHealth;
    state.targetHealth = static_cast<std::int32_t>(std::clamp<std::int64_t>(
        static_cast<std::int64_t>(state.targetHealth) - attack_.damage, 0, 100));
}

void AttackCommand::undo(State& state) noexcept {
    state.targetHealth = before_;
}

void ChangeParamCommand::execute(State& state) noexcept {
    auto& value = change_.parameter == Parameter::health ? state.health : state.power;
    before_ = value;
    value = change_.value;
}

void ChangeParamCommand::undo(State& state) noexcept {
    auto& value = change_.parameter == Parameter::health ? state.health : state.power;
    value = before_;
}

std::unique_ptr<Command> makeCommand(const Action& action) {
    return std::visit([](const auto& data) -> std::unique_ptr<Command> {
        using Type = std::decay_t<decltype(data)>;
        if constexpr (std::same_as<Type, Move>) {
            return makeCommand<MoveCommand>(data);
        } else if constexpr (std::same_as<Type, Attack>) {
            return makeCommand<AttackCommand>(data);
        } else {
            return makeCommand<ChangeParamCommand>(data);
        }
    }, action);
}

bool History::execute(std::unique_ptr<Command> command) {
    if (!command || !valid(command->action())) {
        return false;
    }

    std::lock_guard lock(mutex_);
    commands_.push_back(std::move(command));
    commands_.back()->execute(state_);

    // New input replaces the part of history that could have been redone.
    auto firstUndone = commands_.begin() + static_cast<std::ptrdiff_t>(applied_);
    commands_.erase(firstUndone, std::prev(commands_.end()));
    ++applied_;

    if (commands_.size() > limit_) {
        commands_.pop_front();
        --applied_;
    }
    return true;
}

bool History::undo() {
    std::lock_guard lock(mutex_);
    if (applied_ == 0) {
        return false;
    }
    commands_[applied_ - 1]->undo(state_);
    --applied_;
    return true;
}

bool History::redo() {
    std::lock_guard lock(mutex_);
    if (applied_ == commands_.size()) {
        return false;
    }
    commands_[applied_]->execute(state_);
    ++applied_;
    return true;
}

State History::snapshot() const {
    std::lock_guard lock(mutex_);
    return state_;
}

std::optional<Action> History::lastAction() const {
    std::lock_guard lock(mutex_);
    if (applied_ == 0) {
        return std::nullopt;
    }
    return commands_[applied_ - 1]->action();
}

} // namespace course
