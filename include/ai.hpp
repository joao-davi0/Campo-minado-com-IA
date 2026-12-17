#ifndef AI_HPP
#define AI_HPP

#include "field.hpp"
#include <string>

enum class AIActionType {
    NONE = 0,
    REVEAL,
    TOGGLE_FLAG,
};

struct AIDecision {
    AIActionType type{AIActionType::NONE};
    ushort row{0};
    ushort col{0};
    std::string reason{};
};

class MinesweeperAI {
    private:
        bool in_bounds(int r, int c, const Field& field) const;

    public:
        AIDecision decide_move(const Field& field, bool first_move) const;
};

#endif