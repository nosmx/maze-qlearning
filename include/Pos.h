// comparison operators for Pos struct. 
// compares two Pos objects (coordinates: row and column) for equality and inequality.

#pragma once

struct Pos { int row = 0; int col =0; };

inline bool operator==(const Pos& lhs, const Pos& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Pos& lhs, const Pos& rhs) {
    return !(lhs == rhs);
}

// moves the agent is allowed ot make
enum class Action { Up, Down, Left, Right };

// the result of taking an action in the maze and the reward, and whether the episode is over.
struct StepResult {
    Pos next;
    double reward = 0.0;
    bool done = false;
};


