#include <iostream>
#include "Exceptions.h"
#include <cassert>
#include <string>
using namespace std; 

int main()
{

    //test 1
    const string msg1 = "test message";
    bool caught1 = false;
    try {
        throw MazeFormatError(msg1);
    }
    catch (const MazeFormatError& e) {
        caught1 = true;
        assert(string(e.what()) == msg1);
    }
    assert(caught1);
    
    //test 2

    const string msg2 = "test message 2";
    bool caught2 = false;
    try {
        throw MazeFormatError(msg2);
    }
    catch (const std::runtime_error& e) {
        caught2 = true;
        assert(string(e.what()) == msg2);
    }
    assert(caught2);

    //test 3

    const string msg3 = "test message 3";
    bool caught3 = false;
    try {
        throw MazeFileError(msg3);
    }
    catch (const MazeFileError& e) {
        caught3 = true;
        assert(string(e.what()) == msg3);
    }
    assert(caught3);

    //test 4

    const string msg4 = "test message 4";
    bool caught_file4 = false;
    bool caught_format4 = false;
    try {
        throw MazeFileError(msg4);
    }
    catch (const MazeFormatError& e) {
        caught_format4 = true;
        assert(string(e.what()) == msg4);
        
    }
    catch (const MazeFileError& e) {
        caught_file4 = true;
        assert(string(e.what()) == msg4);
    }
    
    assert(caught_file4);
    assert(!caught_format4);

    cout << "All exception tests passed" << endl;

    return 0;
}
