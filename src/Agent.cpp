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
const size_t REPLAY_CAPACITY = 1000;   // how many recent transitions the replay buffer keeps

Agent::Agent(const Maze& maze, unsigned seed, int replaySamples)
    : maze_(maze), rng_(seed), replay_(REPLAY_CAPACITY), replaySamples_(replaySamples) {
    if (replaySamples < 0) {
        throw invalid_argument("replaySamples must be 0 or more");
    }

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

        // learn from the real move, then remember it
        Transition t{s, a, r.reward, r.next, r.done};
        update(t);
        replay_.push(t);

        // experience replay: learn again from some randomly chosen remembered moves.
        // The maze is deterministic, so an old transition is still a true fact about it.
        uniform_int_distribution<size_t> pick(0, replay_.size() - 1);
        for (int i = 0; i < replaySamples_; ++i) {
            update(replay_.at(pick(rng_)));
        }

        stats.totalReward += r.reward;
        ++stats.steps;
        s = r.next;

        if (r.done) {
            break;
        }
    }
    return stats;
}

// the Q-learning rule: Q(s,a) <- Q(s,a) + alpha * (target - Q(s,a)),
// used for real moves and replayed ones alike
void Agent::update(const Transition& t) {
    // the exit is terminal: there is nothing left to gain, so don't add max Q there
    double target = t.reward;
    if (!t.done) {
        target += GAMMA * maxQ(t.next);
    }

    double& q = q_[t.state][static_cast<int>(t.action)];
    q += ALPHA * (target - q);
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

bool Agent::visited(Pos s) const {
    return q_.find(s) != nullptr;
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
