#include "Positions.h" // описание позиции и функция её восстановления

#include <utility> // std::move передаёт словарь новой доске
#include "../my_except.h" // ошибка при попытке загрузить ходы после победы
#include "Rules.h" // проверка завершения партии при загрузке ходов

std::unique_ptr<Board> CreatePositionBoard(
    const Position &position, std::unique_ptr<IDictionary<Coord, Symbol>> storage) {
    auto board = std::make_unique<Board>(std::move(storage));
    Symbol turn = Symbol::X;
    for (const Coord &coord : position.moves) {
        if (GetWinner(*board) != Symbol::None)
            throw InvalidArgument("в позиции есть ходы после победы");
        board->Place(coord, turn);
        if (turn == Symbol::X)
            turn = Symbol::O;
        else
            turn = Symbol::X;
    }
    return board;
}
