#include <iostream>
#include "Pos.h"
using namespace std;

int main() {
    cout << boolalpha;
    Pos a{1,2};
    Pos b{1,2};
    Pos c{2,3};
    cout << (a == b) << endl;
    cout << (a == c) << endl;
    cout << (a != b) << endl;
    cout << (a != c) << endl;

    Pos d{1,3};
    Pos e{2,2};
    Pos f{2,1};

    cout << (a == e) << endl;
    cout << (a == f) << endl;
    cout << (a != e) << endl;
    cout << (a != f) << endl;
    cout << (a == f) << endl;
    cout << (a != f) << endl;
    cout << (a == d) << endl;
    cout << (a != d) << endl;

    return 0;
}
