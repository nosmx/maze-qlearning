//  Q-learning. See Agent.h for the interface.
#include "Agent.h"
#include "Exceptions.h"

#include <stdexcept>

using namespace std;

// learning settings 
const double ALPHA = 0.1;           // learning rate
const double GAMMA = 1.0;           // no discounting: minimize the total cost
const double EPSILON_START = 1.0;   // first episode: always explore
const double EPSILON_END = 0.05;    // last episode: explore 5% of the time

Agent::Agent(const Maze& maze, unsigned seed) : maze_(maze), rng_(seed) {
    // step cap: 4 x the number of cells the agent can stand on
    int openCells = 0;
    for (int r = 0; r < maze_.rows(); ++r) {
        for (int c = 0; c < maze_.cols(); ++c) {
            if (maze_.at(Pos{r, c}) != '#') {
                ++openCells;
            }
        }
    }
    stepCap_ = 4 * openCells;
}

vector<EpisodeStats> Agent::train(int episodes) {
    if (episodes < 1) {
        throw invalid_argument("number of episodes must be at least 1");
    }

    vector<EpisodeStats> history;
    for (int k = 0; k < episodes; ++k) {
        // epsilon falls in a straight line from EPSILON_START to EPSILON_END
        double epsilon = EPSILON_START;
        if (episodes > 1) {
            epsilon = EPSILON_START - (EPSILON_START - EPSILON_END) * k / (episodes - 1);
        }

        EpisodeStats stats = runEpisode(epsilon);
        stats.episode = k + 1;
        history.push_back(stats);
    }
    return history;
}

EpisodeStats Agent::runEpisode(double epsilon) {
    EpisodeStats stats;
    stats.epsilon = epsilon;

    Pos s = maze_.start();
    while (stats.steps < stepCap_) {
        Action a = chooseAction(s, epsilon);
        StepResult r = maze_.step(s, a);

        // the exit is terminal: there is nothing left to gain, so don't add max Q there
        double target = r.reward;
        if (!r.done) {
            target += GAMMA * maxQ(r.next);
        }

        double& q = q_[s][static_cast<int>(a)];
        q += ALPHA * (target - q);

        stats.totalReward += r.reward;
        ++stats.steps;
        s = r.next;

        if (r.done) {
            break;
        }
    }
    return stats;
}

Action Agent::chooseAction(Pos s, double epsilon) {
    uniform_real_distribution<double> coin(0.0, 1.0);
    if (coin(rng_) < epsilon) {
        uniform_int_distribution<int> randomAction(0, 3);
        return static_cast<Action>(randomAction(rng_));
    }
    return bestAction(s);
}

double Agent::qValue(Pos s, Action a) const {
    const array<double, 4>* values = q_.find(s);
    if (values == nullptr) {
        return 0.0;   // never visited: still at its starting value
    }
    return (*values)[static_cast<int>(a)];
}

Action Agent::bestAction(Pos s) const {
    int best = 0;
    for (int i = 1; i < 4; ++i) {
        if (qValue(s, static_cast<Action>(i)) > qValue(s, static_cast<Action>(best))) {
            best = i;
        }
    }
    return static_cast<Action>(best);
}

double Agent::maxQ(Pos s) const {
    return qValue(s, bestAction(s));
}

Route Agent::extractRoute() const {
    Route route;
    Pos s = maze_.start();
    route.cells.push_back(s);

    while (s != maze_.goal()) {
        if (static_cast<int>(route.cells.size()) > stepCap_) {
            throw NotConvergedError("agent has not converged: the learned route does not reach the exit");
        }
        StepResult r = maze_.step(s, bestAction(s));
        route.totalReward += r.reward;
        s = r.next;
        route.cells.push_back(s);
    }
    return route;
}
