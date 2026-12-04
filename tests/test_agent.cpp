// test_agent.cpp: tests for the Q-learning agent.
// Run from the project root, because the maze paths are relative.
#include <cassert>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "Agent.h"
#include "Exceptions.h"
#include "Maze.h"

using namespace std;

// true if a and b differ by less than a tiny tolerance
bool closeTo(double a, double b) {
    return fabs(a - b) < 1e-6;
}

// true if every step of the route moves to a neighbouring cell (up, down, left or right)
bool stepsAreAdjacent(const Route& route) {
    for (size_t i = 1; i < route.cells.size(); ++i) {
        int dr = abs(route.cells[i].row - route.cells[i - 1].row);
        int dc = abs(route.cells[i].col - route.cells[i - 1].col);
        if (dr + dc != 1) {
            return false;
        }
    }
    return true;
}

int main() {
    Maze small("mazes/small.txt");
    Maze mud("mazes/mud.txt");

    // Test 1: an untrained agent has not learned a route
    Agent untrained(small);
    bool caughtNotConverged = false;
    try {
        untrained.extractRoute();
    } catch (const NotConvergedError&) {
        caughtNotConverged = true;
    }
    assert(caughtNotConverged);

    // Test 2: training needs at least one episode
    bool caughtBadEpisodes = false;
    try {
        untrained.train(0);
    } catch (const invalid_argument&) {
        caughtBadEpisodes = true;
    }
    assert(caughtBadEpisodes);

    // Test 3: train returns one record per episode, with epsilon falling from 1.0 to 0.05
    Agent agent(small);
    vector<EpisodeStats> history = agent.train(2000);
    assert(history.size() == 2000);
    assert(history.front().episode == 1);
    assert(history.back().episode == 2000);
    assert(closeTo(history.front().epsilon, 1.0));
    assert(closeTo(history.back().epsilon, 0.05));

    // Test 4: after training on small.txt, the route goes from S to E by the shortest path
    Route route = agent.extractRoute();
    assert(route.cells.front() == small.start());
    assert(route.cells.back() == small.goal());
    assert(stepsAreAdjacent(route));
    assert(route.cells.size() - 1 == 8);        // the shortest route is 8 steps
    assert(closeTo(route.totalReward, -7.0));   // 7 open cells at -1, then the exit at 0

    // Test 5: with gamma = 1, each Q-value is minus the remaining cost
    Pos s = small.start();
    assert(closeTo(agent.qValue(s, Action::Right), -7.0));   // the optimal route
    assert(closeTo(agent.qValue(s, Action::Down), -9.0));    // down, back up, then 7
    assert(closeTo(agent.qValue(s, Action::Up), -12.0));     // wall bump (-5), then 7
    assert(agent.bestAction(s) == Action::Right);

    // Test 6: on mud.txt the agent takes the longer route that avoids the mud
    Agent mudAgent(mud);
    mudAgent.train(2000);
    Route mudRoute = mudAgent.extractRoute();
    assert(mudRoute.cells.front() == mud.start());
    assert(mudRoute.cells.back() == mud.goal());
    assert(stepsAreAdjacent(mudRoute));
    assert(mudRoute.cells.size() - 1 == 12);
    assert(closeTo(mudRoute.totalReward, -11.0));   // straight through the mud would cost 15
    for (Pos p : mudRoute.cells) {
        assert(mud.at(p) != '~');
    }

    cout << "All agent tests passed" << endl;
    return 0;
}
