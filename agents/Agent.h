#ifndef LABS_AGENT_H
#define LABS_AGENT_H

#include <cstdint> // 64-битные числа для оценки и счётчика узлов
#include <optional> // у завершённой партии нет следующего хода
#include "../game/Board.h" // доска для пробных ходов и координата результата

struct SearchResult {
    std::optional<Coord> move; //означает «координата, если она есть».
    //Если партия закончилась, следующего хода нет. Поэтому ChooseMove() возвращает пустой move.
    //А на пустой доске ход (0, 0) вполне возможен, и тогда move содержит эту координату.

    std::int64_t score{};
    std::uint64_t visited_nodes{}; // исходную доску в счётчик не включаем
};

class Agent {
public:
    // оценивает ходы и возвращает лучший, сохраняя исходную позицию
    virtual SearchResult ChooseMove(Board &board) const = 0;
    virtual ~Agent() = default;
};

#endif //LABS_AGENT_H
