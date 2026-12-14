#include "Rules.h" // объявления функций проверки победы

static int CountInDirection(const Board &board, Coord coord, const Coord &step,
                            Symbol symbol, int limit) {
    int count = 0;
    while (count < limit) {
        const auto next = coord.Offset(step.x, step.y);
        if (!next || board.GetSymbol(*next) != symbol)
            break;
        coord = *next;
        ++count;
    }
    return count;
}

static Symbol FindWinningSymbol(const Board &board, const Coord &coord) {
    const Symbol symbol = board.GetSymbol(coord);
    if (symbol == Symbol::None)
        return Symbol::None;

    constexpr int win_length = 5;
    constexpr Coord directions[] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (const Coord &step : directions) { //step — это ссылка на текущий элемент массива directions
        // центральная фигура уже есть, соседей считаем по обе стороны от неё
        int length = 1 + CountInDirection(board, coord, step, symbol, win_length - 1);
        const Coord opposite{-step.x, -step.y};
        length += CountInDirection(board, coord, opposite, symbol, win_length - length);
        if (length == win_length)
            return symbol;
    }
    return Symbol::None;
}

bool IsWinAt(const Board &board, const Coord &coord) {
    return FindWinningSymbol(board, coord) != Symbol::None;
}

Symbol GetWinner(const Board &board) {
    const auto last_move = board.GetLastMove();
    return last_move ? FindWinningSymbol(board, *last_move) : Symbol::None;
    //Если последний ход есть, проверь победу через его клетку. Если ходов ещё не было, верни Symbol::None
}
