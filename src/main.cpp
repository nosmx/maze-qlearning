// main.cpp: loads (or generates) a maze, trains a Q-learning agent on it, prints the
// learned route, the policy map and a summary, and writes the learning curve to a CSV file.
// Usage: ./maze <maze-file> [episodes]
//        ./maze --generate <rows> <cols> [episodes] [seed]
#include <fstream>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "Agent.h"
#include "Exceptions.h"
#include "Maze.h"
#include "MazeGenerator.h"

using namespace std;

const int DEFAULT_EPISODES = 2000;
const string CURVE_PATH = "output/learning_curve.csv";
const string GENERATED_PATH = "output/generated_maze.txt";

void printUsage(const string& program) {
    cerr << "usage: " << program << " <maze-file> [episodes]" << endl;
    cerr << "       " << program << " --generate <rows> <cols> [episodes] [seed]" << endl;
}

// reads a whole number of at least 1 from text such as "2000".
// name says what the number is, for the error message.
// throws invalid_argument unless the whole text is such a number.
int parsePositiveInt(const string& text, const string& name) {
    size_t used = 0;
    int value = stoi(text, &used);
    if (used != text.size() || value < 1) {
        throw invalid_argument(name + " must be a whole number of at least 1, got '" + text + "'");
    }
    return value;
}

// prints the maze with '*' on every cell of the route except S and E
void printRoute(const Maze& maze, const Route& route) {
    vector<string> picture;
    for (int r = 0; r < maze.rows(); ++r) {
        string line;
        for (int c = 0; c < maze.cols(); ++c) {
            line += maze.at(Pos{r, c});
        }
        picture.push_back(line);
    }

    for (Pos p : route.cells) {
        char ch = maze.at(p);
        if (ch != 'S' && ch != 'E') {
            picture[p.row][p.col] = '*';
        }
    }

    for (const string& line : picture) {
        cout << line << endl;
    }
}

// the arrow drawn for each action in the policy map.
// ASCII, not Unicode arrows: each cell is one char, and a Unicode arrow takes 3 bytes in UTF-8.
char arrowFor(Action a) {
    switch (a) {
        case Action::Up:
            return '^';
        case Action::Down:
            return 'v';
        case Action::Left:
            return '<';
        case Action::Right:
            return '>';
    }
    return '?';   // not reached; stops "control reaches end of function" warnings
}

// prints the maze with the agent's best action as an arrow in every open cell.
// Cells the agent never stood on (for example, cells reachable only through the exit)
// have no learned values, so they are shown as '?'.
void printPolicy(const Maze& maze, const Agent& agent) {
    for (int r = 0; r < maze.rows(); ++r) {
        string line;
        for (int c = 0; c < maze.cols(); ++c) {
            Pos p{r, c};
            char ch = maze.at(p);
            if (ch == '#' || ch == 'E') {
                line += ch;   // walls and the exit have no action
            } else if (!agent.visited(p)) {
                line += '?';
            } else {
                line += arrowFor(agent.bestAction(p));
            }
        }
        cout << line << endl;
    }
}

// writes one CSV row per training episode: episode, steps, total_reward, epsilon.
// throws runtime_error if the file can't be opened (for example, if the folder doesn't exist).
void writeLearningCurve(const string& path, const vector<EpisodeStats>& history) {
    ofstream out(path);
    if (!out) {
        throw runtime_error("cannot write " + path);
    }

    out << "episode,steps,total_reward,epsilon" << endl;
    for (const EpisodeStats& e : history) {
        out << e.episode << "," << e.steps << "," << e.totalReward << "," << e.epsilon << endl;
    }
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }

    try {
        string filename;
        int episodes = DEFAULT_EPISODES;

        if (string(argv[1]) == "--generate") {
            if (argc < 4) {
                printUsage(argv[0]);
                return 1;
            }
            int rows = parsePositiveInt(argv[2], "rows");
            int cols = parsePositiveInt(argv[3], "cols");
            if (argc >= 5) {
                episodes = parsePositiveInt(argv[4], "episodes");
            }

            // no seed given: pick a random one, and print it so the same maze can be made again
            unsigned seed = 0;
            if (argc >= 6) {
                seed = static_cast<unsigned>(parsePositiveInt(argv[5], "seed"));
            } else {
                random_device device;
                seed = uniform_int_distribution<unsigned>(1, 999999)(device);
            }

            MazeGenerator generator(rows, cols, seed);
            saveMaze(generator.generate(), GENERATED_PATH);
            filename = GENERATED_PATH;
            cout << "generated a " << rows << "x" << cols << " maze (seed " << seed << "), saved to "
                 << filename << endl << endl;
        } else {
            filename = argv[1];
            if (argc >= 3) {
                episodes = parsePositiveInt(argv[2], "episodes");
            }
        }

        Maze maze(filename);
        Agent agent(maze);
        vector<EpisodeStats> history = agent.train(episodes);
        Route route = agent.extractRoute();

        // cost is minus the total reward. 0.0 - x instead of -x, because -0.0 would print as "-0"
        double cost = 0.0 - route.totalReward;

        cout << "route:" << endl;
        printRoute(maze, route);
        cout << endl << "policy:" << endl;
        printPolicy(maze, agent);
        cout << endl;
        cout << "route length: " << route.cells.size() - 1 << " steps" << endl;
        cout << "total cost:   " << cost << endl;
        cout << "episodes:     " << episodes << endl;

        writeLearningCurve(CURVE_PATH, history);
        cout << "learning curve: " << CURVE_PATH << endl;
    } catch (const MazeFileError& e) {
        cerr << "error: " << e.what() << endl;
        return 1;
    } catch (const MazeFormatError& e) {
        cerr << "invalid maze: " << e.what() << endl;
        return 1;
    } catch (const NotConvergedError& e) {
        cerr << e.what() << " (try more episodes)" << endl;
        return 1;
    } catch (const exception& e) {
        cerr << "error: " << e.what() << endl;
        return 1;
    }

    return 0;
}
