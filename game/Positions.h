#ifndef LABS_POSITIONS_H
#define LABS_POSITIONS_H

#include <memory> // указатели, владеющие словарём и созданной доской
#include <span> // доступ к неизменяемым спискам позиций и ходов
#include <string_view> // имя позиции для тестов и замеров
#include "Board.h" // доска и типы для её создания

struct Position {
    std::string_view id;
    std::span<const Coord> moves; // ходы в порядке партии, начиная с X
};

// отдаёт готовые позиции из Python-эксперимента для повторяемых замеров
std::span<const Position> GetSamplePositions();

//типа указаетль на массив который ещё и кол-во эл-тов хранит

//std::span — это доступ к уже существующему списку элементов.
//Он запоминает, где находится первый элемент и сколько элементов в списке.
//Сами элементы при этом остаются в исходном массиве.

// создаёт доску на переданном пустом словаре и воспроизводит ходы X и O
std::unique_ptr<Board> CreatePositionBoard(
    const Position &position, std::unique_ptr<IDictionary<Coord, Symbol>> storage);

// всм заново ставит фигуры на пустую доску по готовому списку координат.
#endif //LABS_POSITIONS_H
