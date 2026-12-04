// loads a maze from text file, and check if it is a valid maze.

#pragma once

#include <ostream>
#include <string>
#include <vector>
#include "Pos.h"
#include <memory>
#include "Cell.h"

class Maze {
    // loads maze from filename
    // throws MazeFileError if the file cannot be opened
    // and MazeFormatError if the maze format is invalid
    public:
    explicit Maze(const std::string& filename);

    int rows() const;
    int cols() const;
    Pos start() const;
    Pos goal() const;
    char at(Pos p) const;

    void print(std::ostream& out) const;
    StepResult step(Pos s, Action a) const;

    private:
    std::vector<std::string> grid_;
    Pos start_;
    Pos goal_;

    std::vector<std::vector<std::unique_ptr<Cell>>> cells_;

    void buildCells();
    void readFile(const std::string& filename);
    void checkDimensions(const std::string& filename) const;
    void findStartAndGoal(const std::string& filename);
};
