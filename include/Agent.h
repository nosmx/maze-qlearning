// q-learning agent that learns the cheapest path in a maze by trial and error.

#pragma once

#include <array>
#include <random>
#include <vector>

#include "HashTable.h"
#include "Maze.h"
#include "Pos.h"
#include "RingBuffer.h"

// one move the agent made: from state, taking action, gave reward and led to next.
// done is true only if next is the exit.
struct Transition {
    Pos state;
    Action action = Action::Up;
    double reward = 0.0;
    Pos next;
    bool done = false;
};

struct EpisodeStats {
    int episode = 0;
    int steps = 0;
    double totalReward = 0.0;
    double epsilon = 0.0;
};

// the learned route: every cell from S to E, and the total reward along it
struct Route {
    std::vector<Pos> cells;
    double totalReward = 0.0;
};

class Agent {
public:
    // the maze must outlive the agent, because the agent keeps a reference to it.
    // replaySamples: how many remembered transitions are replayed after each real move
    // (experience replay); 0 turns replay off.
    explicit Agent(const Maze& maze, unsigned seed = 42, int replaySamples = 8);

    // runs the given number of episodes, with epsilon falling from 1.0 to 0.05
    std::vector<EpisodeStats> train(int episodes);

    // follows the best action from S; throws NotConvergedError if it doesn't reach E
    Route extractRoute() const;

    double qValue(Pos s, Action a) const;
    Action bestAction(Pos s) const;

    // true if the agent has ever taken an action from s (so s has learned Q-values)
    bool visited(Pos s) const;

private:
    const Maze& maze_;
    HashTable<Pos, std::array<double, 4>, PosHash> q_;
    std::mt19937 rng_;
    int stepCap_ = 0;
    RingBuffer<Transition> replay_;   // the most recent transitions, oldest overwritten first
    int replaySamples_ = 0;

    void update(const Transition& t);
    EpisodeStats runEpisode(double epsilon);
    Action chooseAction(Pos s, double epsilon);
    double maxQ(Pos s) const;
};
