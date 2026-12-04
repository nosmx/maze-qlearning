// Pos (a position in the grid) with == and !=, PosHash (so a Pos can be a
// HashTable key), Action (a move the agent can make), and StepResult (what Maze::step returns).

#pragma once
#include <cstddef>

struct Pos { int row = 0; int col = 0; };

inline bool operator==(const Pos& lhs, const Pos& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Pos& lhs, const Pos& rhs) {
    return !(lhs == rhs);
}

// hash function object for Pos, so a Pos can be a HashTable key
struct PosHash {
    std::size_t operator()(const Pos& p) const {
        return static_cast<std::size_t>(p.row) * 31 + static_cast<std::size_t>(p.col);
    }
};

// moves the agent is allowed to make
enum class Action { Up, Down, Left, Right };

// the result of taking an action in the maze and the reward, and whether the episode is over.
struct StepResult {
    Pos next;
    double reward = 0.0;
    bool done = false;
};


