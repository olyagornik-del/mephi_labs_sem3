#ifndef LABS_BOARD_H
#define LABS_BOARD_H

#include <memory> // std::unique_ptr владеет словарём доски
#include <optional> // для последнего хода, который на пустой доске отсутствует
#include "../atd/IDictionary.h" // общий интерфейс для обоих словарей
#include "../core/DynamicArray.h" // массив для истории ходов
#include "Coord.h" // координата служит ключом клетки
#include "Symbol.h" // символы X, O и признак пустой клетки

class Board {
private:
    std::unique_ptr<IDictionary<Coord, Symbol>> cells;
    DynamicArray<Coord> history;

public:
    // принимает пустой словарь, в котором доска будет хранить фигуры
    explicit Board(std::unique_ptr<IDictionary<Coord, Symbol>> storage);

    // доска владеет своим словарём, копирование запрещено
    Board(const Board &) = delete;
    Board &operator=(const Board &) = delete;

    // читает символ в клетке, для свободной клетки возвращает None
    Symbol GetSymbol(const Coord &coord) const;

    // проверяет, свободна ли клетка для хода
    bool IsEmpty(const Coord &coord) const;

    // ставит X или O и запоминает ход для отмены
    void Place(const Coord &coord, Symbol symbol);

    // снимает последнюю фигуру и возвращает её координату
    Coord Undo();

    // возвращает координату последнего хода, на пустой доске — nullopt
    std::optional<Coord> GetLastMove() const;

    // возвращает количество ходов в текущей позиции
    int GetCount() const;

    // читает координату хода по индексу, начиная с нуля
    Coord GetMoveCoord(int index) const;
};

#endif //LABS_BOARD_H
