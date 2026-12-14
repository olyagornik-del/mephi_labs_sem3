#ifndef LABS_HEURISTIC_H
#define LABS_HEURISTIC_H

#include <cstdint> // 64-битная оценка для суммы весов на большой доске
#include "../game/Board.h" // позиция и символ игрока для оценки

// возвращает сумму весов линий игрока за вычетом суммы весов линий соперника
std::int64_t EvaluatePosition(const Board &board, Symbol player);

#endif //LABS_HEURISTIC_H
