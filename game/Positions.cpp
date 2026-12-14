#include "Positions.h" // описание готовой позиции и функция её загрузки

#include <utility> // std::move передаёт словарь новой доске
#include "../my_except.h" // ошибка при попытке загрузить ходы после победы
#include "Rules.h" // проверка завершения партии при загрузке ходов

std::span<const Position> GetSamplePositions() {
    // порядок ходов взят из experiments/perf_benchmark.py
    static constexpr Coord opening[] = {{0, 0}};
    static constexpr Coord midgame[] = {
        {0, 0}, {1, 0}, {0, 1}, {1, 1}, {2, 2},
        {2, 1}, {-1, -1}, {0, 2}, {2, 0},
    };
    static constexpr Coord tactical[] = {
        {0, 0}, {0, 5}, {1, 0}, {1, 5}, {2, 0},
    };
    static constexpr Position positions[] = {
        {"pos1_opening", opening},
        {"pos2_midgame", midgame},
        {"pos3_tactical", tactical},
    };
    return positions;
}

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
