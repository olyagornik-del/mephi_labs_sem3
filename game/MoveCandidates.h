#ifndef LABS_MOVECANDIDATES_H
#define LABS_MOVECANDIDATES_H

#include <vector> // список ходов в порядке координат
#include "Board.h" // доска и координаты сыгранных клеток

// собирает свободные клетки в радиусе 2 от фигур в порядке x, затем y
// на пустой доске предлагает (0, 0)
std::vector<Coord> GetMoveCandidates(const Board &board);

#endif //LABS_MOVECANDIDATES_H
