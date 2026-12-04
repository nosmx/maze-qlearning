// cell heirachy: each kind of maze cell has its own reward and behavior.
// whether the agent is allowed to enter it and how to interact with it.

#pragma once

#include <memory>
#include <stdexcept>
#include <string>

// reward for hitting wall
const double wall_reward = -5.0;

// abstract base class
class Cell {
    public:
        virtual ~Cell() = default;

        //reward for entering this cell
        virtual double reward() const = 0;
        //whether the agent is allowed to enter this cell
        virtual bool passable() const = 0;
        // character used to draw this cell
        virtual char symbol() const = 0;
};

class Wall : public Cell {
    public: 
    double reward() const override { return wall_reward; }
    bool passable() const override { return false; }
    char symbol() const override { return '#'; }
};

class Open : public Cell {
    public:
    double reward() const override { return -1.0; }
    bool passable() const override { return true; }
    char symbol() const override { return '.'; }
};

class Mud : public Cell {
    public: 
    double reward() const override { return -3.0; }
    bool passable() const override { return true; }
    char symbol() const override { return '~'; }
};

class Goal : public Cell {
    public: 
    double reward() const override { return 0.0; }
    bool passable() const override { return true; }
    char symbol() const override { return 'E'; }
};

inline std::unique_ptr<Cell> makeCell(char ch) {
    switch (ch) {
        case '#':
        return std::make_unique<Wall>();
        case '.':
        return std::make_unique<Open>();
        case 'S':
        return std::make_unique<Open>();
        case '~':
        return std::make_unique<Mud>();
        case 'E':
        return std::make_unique<Goal>();
        default:
        throw std::invalid_argument(std::string("unknown cell character: ") + ch);
    }
}
