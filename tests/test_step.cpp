#include <cassert>
#include <iostream>
#include "Maze.h"

using namespace std;

bool checkStep(const Maze& maze, Pos from, Action a,
               Pos expectedNext, double expectedReward, bool expectedDone) {
    StepResult r = maze.step(from, a);
    return r.next == expectedNext && r.reward == expectedReward && r.done == expectedDone;
}

int main() {
    Maze small("mazes/small.txt");
    Maze mud("mazes/mud.txt");
    Maze noBorder("mazes/no_border.txt");

    // test if moving into wall leaves agent as is, and appropriately assigns reward.
    assert(checkStep(small, Pos{1, 1}, Action::Up,   Pos{1, 1}, -5.0, false));
    assert(checkStep(small, Pos{1, 1}, Action::Left, Pos{1, 1}, -5.0, false));

    // test if moving into open cell costs -1
    assert(checkStep(small, Pos{1, 1}, Action::Right, Pos{1, 2}, -1.0, false));
    assert(checkStep(small, Pos{1, 1}, Action::Down,  Pos{2, 1}, -1.0, false));
    assert(checkStep(small, Pos{2, 1}, Action::Up,    Pos{1, 1}, -1.0, false));
    assert(checkStep(small, Pos{1, 2}, Action::Left,  Pos{1, 1}, -1.0, false));

    // test reaching exist gives the reward 0 and ends the episode.
    assert(checkStep(small, Pos{4, 5}, Action::Down, Pos{5, 5}, 0.0, true));

    // test moving into mud cell cost -3
    assert(checkStep(mud, Pos{1, 1}, Action::Right, Pos{1, 2}, -3.0, false));

    // test on maze with no border that if moving off the edge acts like hitting a wall.
    assert(checkStep(noBorder, Pos{0, 0}, Action::Up,    Pos{0, 0}, -5.0, false));
    assert(checkStep(noBorder, Pos{0, 1}, Action::Right, Pos{0, 2}, 0.0, true));

    cout << "All step test passed" << endl;
    return 0;
}


