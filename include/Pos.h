// comparison operators for Pos struct. 
// compares two Pos objects (coordinates: row and column) for equality and inequality.

#pragma once
#include <cstddef>

struct Pos { int row = 0; int col =0; };

inline bool operator==(const Pos& lhs, const Pos& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Pos& lhs, const Pos& rhs) {
    return !(lhs == rhs);
}

// hash function objhect for Pos, so a Pos can be a Hashtable key
struct PosHash {
    std::size_t operator()(const Pos& p) const {
        return static_cast<std::size_t>(p.row) * 31 + static_cast<std::size_t>(p.col);
    }
};

// moves the agent is allowed ot make
enum class Action { Up, Down, Left, Right };

// the result of taking an action in the maze and the reward, and whether the episode is over.
struct StepResult {
    Pos next;
    double reward = 0.0;
    bool done = false;
};


