#ifndef LABS_MOVECANDIDATES_H
#define LABS_MOVECANDIDATES_H

#include <vector> // список ходов в порядке координат
#include "../game/Board.h" // доска и координаты сыгранных клеток

// собирает свободные клетки в радиусе 2 от фигур в порядке x, затем y
// на пустой доске предлагает (0, 0)
std::vector<Coord> GetMoveCandidates(const Board &board);

//GetOrderedMoveCandidates() нужен, чтобы решить, в каком порядке пробовать ходы.
//Он берёт готовый список из GetMoveCandidates() и сортирует его.
std::vector<Coord> GetOrderedMoveCandidates(const Board &board);
// ставит ближние к последнему ходу клетки первыми, при равенстве сравнивает координаты

#endif //LABS_MOVECANDIDATES_H
