// test_generator.cpp: tests for MazeGenerator.
// BFS and Dijkstra appear only here, in the tests, to check the generated mazes
// and to confirm the agent's routes are the cheapest possible.
// Run from the project root (it writes a temporary maze file into output/).
#include <cassert>
#include <climits>
#include <cmath>
#include <cstdio>
#include <functional>
#include <iostream>
#include <queue>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "Agent.h"
#include "Maze.h"
#include "MazeGenerator.h"

using namespace std;

const string TEST_PATH = "output/test_generated_maze.txt";
const int DR[] = {-1, 1, 0, 0};
const int DC[] = {0, 0, -1, 1};

int countOpen(const vector<string>& grid) {
    int count = 0;
    for (const string& row : grid) {
        for (char ch : row) {
            if (ch != '#') {
                ++count;
            }
        }
    }
    return count;
}

// number of pairs of neighbouring open cells (each pair counted once)
int countConnections(const vector<string>& grid) {
    int count = 0;
    for (size_t r = 0; r + 1 < grid.size(); ++r) {
        for (size_t c = 0; c + 1 < grid[r].size(); ++c) {
            if (grid[r][c] == '#') {
                continue;
            }
            if (grid[r][c + 1] != '#') {
                ++count;
            }
            if (grid[r + 1][c] != '#') {
                ++count;
            }
        }
    }
    return count;
}

// number of open cells reachable from S (at row 1, col 1), by breadth-first search
int reachableFromStart(const vector<string>& grid) {
    vector<vector<bool>> seen(grid.size(), vector<bool>(grid[0].size(), false));
    queue<pair<int, int>> frontier;
    frontier.push({1, 1});
    seen[1][1] = true;
    int count = 0;
    while (!frontier.empty()) {
        auto [r, c] = frontier.front();
        frontier.pop();
        ++count;
        for (int k = 0; k < 4; ++k) {
            int nr = r + DR[k];
            int nc = c + DC[k];
            if (grid[nr][nc] != '#' && !seen[nr][nc]) {
                seen[nr][nc] = true;
                frontier.push({nr, nc});
            }
        }
    }
    return count;
}

// cost of moving onto a cell, matching the rewards: open 1, mud 3, exit 0
int moveCost(char ch) {
    if (ch == '~') {
        return 3;
    }
    if (ch == 'E') {
        return 0;
    }
    return 1;
}

// cheapest total cost from S to E, by Dijkstra's algorithm
int cheapestCost(const Maze& maze) {
    vector<vector<int>> dist(maze.rows(), vector<int>(maze.cols(), INT_MAX));
    using Entry = pair<int, pair<int, int>>;   // (distance, (row, col))
    priority_queue<Entry, vector<Entry>, greater<Entry>> frontier;
    Pos s = maze.start();
    dist[s.row][s.col] = 0;
    frontier.push({0, {s.row, s.col}});
    while (!frontier.empty()) {
        auto [d, cell] = frontier.top();
        frontier.pop();
        auto [r, c] = cell;
        if (d > dist[r][c]) {
            continue;
        }
        for (int k = 0; k < 4; ++k) {
            int nr = r + DR[k];
            int nc = c + DC[k];
            if (nr < 0 || nc < 0 || nr >= maze.rows() || nc >= maze.cols()) {
                continue;
            }
            char ch = maze.at(Pos{nr, nc});
            if (ch == '#') {
                continue;
            }
            int nd = d + moveCost(ch);
            if (nd < dist[nr][nc]) {
                dist[nr][nc] = nd;
                frontier.push({nd, {nr, nc}});
            }
        }
    }
    Pos e = maze.goal();
    return dist[e.row][e.col];
}

bool throwsInvalidArgument(function<void()> action) {
    try {
        action();
    } catch (const invalid_argument&) {
        return true;
    }
    return false;
}

int main() {
    // Test 1: right size, solid border, S at the top left, E at the bottom right, valid characters
    MazeGenerator generator(11, 15, 1);
    vector<string> grid = generator.generate();
    assert(grid.size() == 11);
    for (size_t r = 0; r < grid.size(); ++r) {
        assert(grid[r].size() == 15);
        for (size_t c = 0; c < grid[r].size(); ++c) {
            char ch = grid[r][c];
            assert(ch == '#' || ch == '.' || ch == '~' || ch == 'S' || ch == 'E');
            bool onBorder = r == 0 || c == 0 || r == grid.size() - 1 || c == grid[r].size() - 1;
            if (onBorder) {
                assert(ch == '#');
            }
        }
    }
    assert(grid[1][1] == 'S');
    assert(grid[9][13] == 'E');

    // Test 2: every open cell can be reached from S
    assert(reachableFromStart(grid) == countOpen(grid));

    // Test 3: with no extra loops the maze is a tree (exactly one path between any two cells):
    // a connected set of V cells with V - 1 connections has no cycles
    MazeGenerator perfect(21, 21, 2);
    vector<string> tree = perfect.generate(0.0, 0.0);
    assert(reachableFromStart(tree) == countOpen(tree));
    assert(countConnections(tree) == countOpen(tree) - 1);

    // Test 4: with loops there are more connections than in a tree, so more than one route
    MazeGenerator loopy(21, 21, 2);
    vector<string> withLoops = loopy.generate(0.3, 0.0);
    assert(countConnections(withLoops) > countOpen(withLoops) - 1);

    // Test 5: the same seed gives the same maze; a different seed gives a different one
    MazeGenerator first(15, 15, 42);
    MazeGenerator again(15, 15, 42);
    MazeGenerator other(15, 15, 43);
    vector<string> firstMaze = first.generate();
    assert(again.generate() == firstMaze);
    assert(other.generate() != firstMaze);

    // Test 6: invalid sizes and chances are rejected
    assert(throwsInvalidArgument([] { MazeGenerator g(10, 11, 1); }));   // even
    assert(throwsInvalidArgument([] { MazeGenerator g(3, 11, 1); }));    // too small
    assert(throwsInvalidArgument([] { MazeGenerator g(11, 53, 1); }));   // too big
    assert(throwsInvalidArgument([] { MazeGenerator g(11, 11, 1); g.generate(1.5, 0.0); }));

    // Test 7: a saved maze loads as a valid Maze
    saveMaze(grid, TEST_PATH);
    Maze loaded(TEST_PATH);
    assert(loaded.rows() == 11);
    assert(loaded.cols() == 15);
    assert((loaded.start() == Pos{1, 1}));
    assert((loaded.goal() == Pos{9, 13}));

    // Test 8: on generated mazes with loops and mud, the agent's route is the cheapest one
    for (unsigned seed = 1; seed <= 5; ++seed) {
        MazeGenerator g(11, 11, seed);
        saveMaze(g.generate(0.1, 0.1), TEST_PATH);
        Maze maze(TEST_PATH);
        Agent agent(maze);
        agent.train(2000);
        Route route = agent.extractRoute();
        assert(route.cells.back() == maze.goal());
        assert(fabs(-route.totalReward - cheapestCost(maze)) < 1e-9);
    }

    remove(TEST_PATH.c_str());   // delete the temporary maze file
    cout << "All generator tests passed" << endl;
    return 0;
}
