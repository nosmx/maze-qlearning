// test for loading, and validating maze structures and printing mazes

#include "Maze.h"
#include <iostream>
#include <cassert>
#include <stdexcept>
#include <string>
#include <sstream>
#include "Exceptions.h"
using namespace std;

// returns true if loading filename throws MazeFormatError
bool throwsFormatError(const string& filename) {
    try {
        Maze m(filename);
    } catch (const MazeFormatError&) {
        return true;
    }
    return false;
}

int main() {
    // test 1: small.txt maze loads with right size, start, and goal positions
    Maze small("mazes/small.txt");
    assert(small.rows() == 7);
    assert(small.cols() == 7);
    assert((small.start() == Pos{1, 1}));
    assert((small.goal() == Pos{5, 5}));
    assert(small.at(small.start()) == 'S');
    assert(small.at(small.goal()) == 'E');
    assert((small.at(Pos{0, 0}) == '#'));

    // test 2: mud.txt loads, and mud cells are accounted for
    Maze mud("mazes/mud.txt");
    assert((mud.start() == Pos{1, 1}));
    assert((mud.goal() == Pos{5, 5}));
    assert((mud.at(Pos{1, 2}) == '~'));

    // test 3: print and writes maze
    ostringstream out;
    small.print(out);
    assert(out.str() == "#######\n"
                        "#S....#\n"
                        "#.###.#\n"
                        "#.#...#\n"
                        "#.#.#.#\n"
                        "#...#E#\n"
                        "#######\n");

    // test 4: each invalid maze file throws MazeFormatError
    assert(throwsFormatError("mazes/bad_no_exit.txt"));
    assert(throwsFormatError("mazes/bad_two_starts.txt"));
    assert(throwsFormatError("mazes/bad_ragged.txt"));
    assert(throwsFormatError("mazes/empty.txt"));
    assert(throwsFormatError("mazes/bad_unknown_char.txt"));

    // test 5: a missing file throws MazeFileError
    bool caughtFile = false;
    try {
        Maze missing("mazes/do_not_exist.txt");
    } catch (const MazeFileError&) {
        caughtFile = true;
    }
    assert(caughtFile);

    // test 6: at() throws for positions outside the maze grid
    bool caughtRange = false;
    try {
        small.at(Pos{-1, 0});
    } catch (const out_of_range&) {
        caughtRange = true;
    }
    assert(caughtRange);

    cout << "All maze tests passed" << endl;

    return 0;
}


