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

} // namespace course
