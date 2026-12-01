#ifndef POSITION_H
#define POSITION_H

#include <cstdlib>

// Coordenada de una celda dentro de la grilla de una Location.
struct Position {
    int x;
    int y;

    bool operator==(const Position& other) const { return x == other.x && y == other.y; }
    bool operator!=(const Position& other) const { return !(*this == other); }
    // Por filas, para poder usarla de clave en un std::map.
    bool operator<(const Position& other) const { return y != other.y ? y < other.y : x < other.x; }
};

inline bool are_within(const Position& a, const Position& b, int cells) {
    return std::abs(a.x - b.x) <= cells && std::abs(a.y - b.y) <= cells;
}

inline bool are_adjacent(const Position& a, const Position& b) { return are_within(a, b, 1); }

#endif  // POSITION_H
