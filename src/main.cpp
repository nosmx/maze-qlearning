// loads a maze, trains a Q-learning agent on it, and prints the learned route.
// Usage: ./maze <maze-file> [episodes]
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Agent.h"
#include "Exceptions.h"
#include "Maze.h"

using namespace std;

const int DEFAULT_EPISODES = 2000;

// reads the number of episodes from text such as "2000".
// throws invalid_argument unless the whole text is a whole number of at least 1.
int parseEpisodes(const string& text) {
    size_t used = 0;
    int value = stoi(text, &used);
    if (used != text.size() || value < 1) {
        throw invalid_argument("episodes must be a whole number of at least 1, got '" + text + "'");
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

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "usage: " << argv[0] << " <maze-file> [episodes]" << endl;
        return 1;
    }

    string filename = argv[1];

    try {
        int episodes = DEFAULT_EPISODES;
        if (argc >= 3) {
            episodes = parseEpisodes(argv[2]);
        }

        Maze maze(filename);
        Agent agent(maze);
        agent.train(episodes);
        Route route = agent.extractRoute();

        // cost is minus the total reward. 0.0 - x instead of -x, because -0.0 would print as "-0"
        double cost = 0.0 - route.totalReward;

        printRoute(maze, route);
        cout << "route length: " << route.cells.size() - 1 << " steps" << endl;
        cout << "total cost:   " << cost << endl;
        cout << "episodes:     " << episodes << endl;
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
