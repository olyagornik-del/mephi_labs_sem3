#ifndef LABS_RULES_H
#define LABS_RULES_H

#include "Board.h" // доска, координаты и символы для проверки победы

// правила победы и эвристика проверяют одни и те же направления
inline constexpr int WIN_LENGTH = 5;
inline constexpr Coord LINE_DIRECTIONS[] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};

// проверяет, проходит ли через клетку линия из пяти или больше одинаковых фигур
bool IsWinAt(const Board &board, const Coord &coord);
// то есть это проверка, если уже поставленный символ привёл нас к победе

// проверяет линии через последний ход и возвращает X, O или None
Symbol GetWinner(const Board &board);

#endif //LABS_RULES_H
