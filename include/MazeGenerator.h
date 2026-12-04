// MazeGenerator: makes random mazes with the recursive backtracker algorithm,
// then removes some extra walls to create loops (so there is more than one route)
// and turns some open cells into mud.

#pragma once

#include <random>
#include <string>
#include <vector>

class MazeGenerator {
public:
    // rows and cols must be odd numbers from 5 to 51.
    // The same seed always gives the same maze.
    MazeGenerator(int rows, int cols, unsigned seed);

    // returns the maze as rows of text, with S at the top left and E at the bottom right.
    // loopChance: chance (0 to 1) that each remaining wall between two passages is removed
    // mudChance:  chance (0 to 1) that each open cell becomes mud
    std::vector<std::string> generate(double loopChance = 0.1, double mudChance = 0.1);

private:
    int rows_;
    int cols_;
    std::mt19937 rng_;
    std::vector<std::string> grid_;

    void carve(int r, int c);
    void addLoops(double loopChance);
    void addMud(double mudChance);
};

// writes a maze to a text file, one row per line.
// throws std::runtime_error if the file can't be opened.
void saveMaze(const std::vector<std::string>& grid, const std::string& path);
