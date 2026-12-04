#include "Maze.h"
#include "Exceptions.h"
#include <fstream>
#include <utility>
using namespace std;

Maze::Maze(const string& filename) {
    readFile(filename);
    checkDimensions(filename);
    findStartAndGoal(filename);
    buildCells();
}

int Maze::rows() const {
    return static_cast<int>(grid_.size());
}

int Maze::cols() const {
    return static_cast<int>(grid_[0].size());
}

Pos Maze::start() const {
    return start_;
}

Pos Maze::goal() const {
    return goal_;
}

char Maze::at(Pos p) const {
    return grid_.at(p.row).at(p.col);
}

void Maze::print(ostream& out) const {
    for (const string& row : grid_) {
        out << row << endl;
    }
}

StepResult Maze::step(Pos s, Action a) const {
    Pos next = s;
    switch (a) {
        case Action::Up:
            --next.row;
            break;
        case Action::Down:
            ++next.row;
            break;
        case Action::Left:
            --next.col;
            break;
        case Action::Right:
            ++next.col;
            break;
    }

    if (next.row < 0 || next.row >= rows() || next.col < 0 || next.col >= cols()) {
        return StepResult{s, wall_reward, false};
    }

    const Cell& cell = *cells_[next.row][next.col];

    if (!cell.passable()) {
        return StepResult{s, cell.reward(), false};
    }

    return StepResult{next, cell.reward(), next == goal_};
}

void Maze::readFile(const string& filename) {
    ifstream in(filename);
    if (!in) {
        throw MazeFileError("cannot open maze file: " + filename);
    }

    string line;
    while (getline(in, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }

        grid_.push_back(line);
    }

    while (!grid_.empty() && grid_.back().empty()) {
        grid_.pop_back();
    }
}

void Maze::checkDimensions(const string& filename) const {
    if (grid_.empty()) {
        throw MazeFormatError(filename + ": maze is empty");
    }

    const size_t width = grid_[0].size();
    for (size_t r = 1; r < grid_.size(); ++r) {
        if (grid_[r].size() != width) {
            throw MazeFormatError(filename + ": row " + to_string(r) + " has length " + to_string(grid_[r].size()) + ", expected " + to_string(width));
        }
    }
}

void Maze::findStartAndGoal(const string& filename) {
    int startCount = 0;
    int goalCount = 0;

    for (int r = 0; r < rows(); ++r) {
        for (int c = 0; c < cols(); ++c) {
            char ch = grid_[r][c];
            if (ch == 'S') {
                ++startCount;
                start_ = Pos{r, c};
            } else if (ch == 'E') {
                ++goalCount;
                goal_ = Pos{r, c};
            } else if (ch != '#' && ch != '.' && ch != '~') {
                throw MazeFormatError(filename + ": unknown character '" + ch + "' at row " + to_string(r) + ", col " + to_string(c));
            }
        }
    }

    if (startCount != 1) {
        throw MazeFormatError(filename + ": expected exactly 1 'S', found " + to_string(startCount));
    }
    if (goalCount != 1) {
        throw MazeFormatError(filename + ": expected exactly 1 'E', found " + to_string(goalCount));
    }
}

void Maze::buildCells() {
    for (const string& line : grid_) {
        vector<unique_ptr<Cell>> row;
        for (char ch : line) {
            row.push_back(makeCell(ch));
        }
        cells_.push_back(std::move(row));
    }
}
