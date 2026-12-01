#pragma once

struct Pos { int row = 0; int col =0; };

inline bool operator==(const Pos& lhs, const Pos& rhs) {
    return lhs.row == rhs.row && lhs.col == rhs.col;
}

inline bool operator!=(const Pos& lhs, const Pos& rhs) {
    return !(lhs == rhs);
}


