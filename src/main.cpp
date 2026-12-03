// loads a maze file from the command line and prints it.

#include <iostream>
#include <string>
#include "Maze.h"
#include "Exceptions.h"
using namespace std;

int main(int argc, char* argv[]) {
    if (argc < 2) {
        cerr << "usage: " << argv[0] << " <maze_file>" << endl;
        return 1;
    }

    string filename = argv[1];

    try {
        Maze maze(filename);

        maze.print(cout);
        cout << "size:  " << maze.rows() << "x" << maze.cols() << endl;
        cout << "start: (" << maze.start().row << ", " << maze.start().col << ")" << endl;
        cout << "goal:  (" << maze.goal().row << ", " << maze.goal().col << ")" << endl;
    } catch (const MazeFileError& e) {
        cerr << "error: " << e.what() << endl;
        return 1;
    } catch (const MazeFormatError& e) {
        cerr << "invalid maze: " << e.what() << endl;
        return 1;
    }

    return 0;
}
