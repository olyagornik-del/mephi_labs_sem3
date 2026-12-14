#include "Heuristic.h" // объявление функции оценки позиции

#include "../game/Rules.h" // длина победной линии и четыре направления
#include "../my_except.h" // ошибка при передаче символа пустой клетки

// веса из agents/heuristic.py, столбцы соответствуют 0, 1 и 2 свободным концам
static constexpr int line_weights[WIN_LENGTH][3] = {
    {0, 0, 0},             // длина 0
    {0, 0, 0},             // длина 1
    {0, 10, 100},          // длина 2
    {0, 500, 5'000},       // длина 3
    {0, 10'000, 100'000},  // длина 4
};
static constexpr int win_pattern_score = 1'000'000;

static int EvaluateLine(const Board &board, const Coord &start,
                        const Coord &step, Symbol symbol) {
    int open_ends = 0;
    const auto before = start.Offset(-step.x, -step.y);
    if (before) {
        const Symbol previous = board.GetSymbol(*before);
        // если сзади есть такая же фигура, эту линию посчитаем от её начала
        if (previous == symbol)
            return 0;
        if (previous == Symbol::None)
            ++open_ends;
    }

    int length = 1;
    auto next = start.Offset(step.x, step.y);
    while (next) {
        const Symbol next_symbol = board.GetSymbol(*next);
        if (next_symbol == Symbol::None)
            ++open_ends;
        if (next_symbol != symbol)
            break;
        ++length;
        if (length == WIN_LENGTH)
            return win_pattern_score;
        next = next->Offset(step.x, step.y);
    }
    return line_weights[length][open_ends];
}

std::int64_t EvaluatePosition(const Board &board, Symbol player) {
    if (player != Symbol::X && player != Symbol::O)
        throw InvalidArgument("для оценки позиции нужно выбрать X или O");

    std::int64_t score = 0;
    for (int i = 0; i < board.GetCount(); ++i) {
        const Coord coord = board.GetMoveCoord(i);
        const Symbol symbol = board.GetSymbol(coord);
        int cell_score = 0;
        for (const Coord &step : LINE_DIRECTIONS)
            cell_score += EvaluateLine(board, coord, step, symbol);

        if (symbol == player)
            score += cell_score;
        else
            score -= cell_score;
    }
    return score;
}
