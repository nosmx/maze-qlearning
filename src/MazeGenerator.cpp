// MazeGenerator.cpp: recursive backtracker maze generation. See MazeGenerator.h.
#include "MazeGenerator.h"
#include "Pos.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <stdexcept>

using namespace std;

const int MIN_SIZE = 5;
const int MAX_SIZE = 51;   // keeps the recursion shallow and training fast

MazeGenerator::MazeGenerator(int rows, int cols, unsigned seed)
    : rows_(rows), cols_(cols), rng_(seed) {
    // cells sit at odd coordinates and walls between them at even ones,
    // so odd sizes give a full border of walls
    for (int size : {rows, cols}) {
        if (size < MIN_SIZE || size > MAX_SIZE || size % 2 == 0) {
            throw invalid_argument("maze rows and cols must be odd numbers from 5 to 51, got " + to_string(size));
        }
    }
}

vector<string> MazeGenerator::generate(double loopChance, double mudChance) {
    if (loopChance < 0.0 || loopChance > 1.0 || mudChance < 0.0 || mudChance > 1.0) {
        throw invalid_argument("loopChance and mudChance must be between 0 and 1");
    }

    grid_ = vector<string>(rows_, string(cols_, '#'));   // start with solid walls
    carve(1, 1);                                          // a perfect maze: exactly one path between any two cells
    addLoops(loopChance);                                 // extra openings give a choice of routes
    addMud(mudChance);

    grid_[1][1] = 'S';
    grid_[rows_ - 2][cols_ - 2] = 'E';
    return grid_;
}

// recursive backtracker: open cell (r, c), then visit its unvisited neighbours
// (two cells away) in random order, knocking down the wall in between.
// When a cell has no unvisited neighbours, the function returns, and the
// call stack takes us back to the previous cell: that is the "backtracking".
void MazeGenerator::carve(int r, int c) {
    grid_[r][c] = '.';

    array<Pos, 4> directions = {Pos{-2, 0}, Pos{2, 0}, Pos{0, -2}, Pos{0, 2}};
    shuffle(directions.begin(), directions.end(), rng_);

    for (const Pos& d : directions) {
        int nr = r + d.row;
        int nc = c + d.col;
        bool inside = nr >= 1 && nr <= rows_ - 2 && nc >= 1 && nc <= cols_ - 2;
        if (inside && grid_[nr][nc] == '#') {
            grid_[r + d.row / 2][c + d.col / 2] = '.';   // the wall between the two cells
            carve(nr, nc);
        }
    }
}

// a wall with exactly one odd coordinate lies between two cells. After carve(),
// every cell is connected, so removing such a wall creates a loop.
void MazeGenerator::addLoops(double loopChance) {
    uniform_real_distribution<double> chance(0.0, 1.0);
    for (int r = 1; r < rows_ - 1; ++r) {
        for (int c = 1; c < cols_ - 1; ++c) {
            bool betweenTwoCells = (r % 2) != (c % 2);
            if (grid_[r][c] == '#' && betweenTwoCells && chance(rng_) < loopChance) {
                grid_[r][c] = '.';
            }
        }
    }
}

void MazeGenerator::addMud(double mudChance) {
    uniform_real_distribution<double> chance(0.0, 1.0);
    for (string& row : grid_) {
        for (char& ch : row) {
            if (ch == '.' && chance(rng_) < mudChance) {
                ch = '~';
            }
        }
    }
}

void saveMaze(const vector<string>& grid, const string& path) {
    ofstream out(path);
    if (!out) {
        throw runtime_error("cannot write " + path);
    }
    for (const string& row : grid) {
        out << row << '\n';
    }
}
