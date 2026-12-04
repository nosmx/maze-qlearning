// test for cell hierarchy and makeCell

#include <cassert>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "Cell.h"

using namespace std;

int main() {
    // test each kind of cell has right reward, passability, and symbol:
    unique_ptr<Cell> wall = makeCell('#');
    assert(wall->reward() == -5.0);
    assert(!wall->passable());
    assert(wall->symbol() == '#');

    unique_ptr<Cell> open = makeCell('.');
    assert(open->reward() == -1.0);
    assert(open->passable());
    assert(open->symbol() == '.');

    unique_ptr<Cell> mud = makeCell('~');
    assert(mud->reward() == -3.0);
    assert(mud->passable());
    assert(mud->symbol() == '~');

    unique_ptr<Cell> goal = makeCell('E');
    assert(goal->reward() == 0.0);
    assert(goal->passable());
    assert(goal->symbol() == 'E');

    // test 'S" becomes an open cell
    unique_ptr<Cell> start = makeCell('S');
    assert(start->reward() == -1.0);
    assert(start->passable());
    assert(start->symbol() == '.');

    // test different kinds of cells can be stored together and used through cell pointers
    vector<unique_ptr<Cell>> row;
    for (char ch : string("#.~E")) {
        row.push_back(makeCell(ch));
    }
    string drawn;
    for (const unique_ptr<Cell>& cell : row) {
        drawn += cell->symbol();
    }
    assert(drawn == "#.~E");

    // test an unknown character throws invalid_argument
    bool caught = false;
    try {
        makeCell('X');
    } catch (const invalid_argument&) {
        caught = true;
    }
    assert(caught);

    cout << "All cell tests passed" << endl;
    return 0;

}
