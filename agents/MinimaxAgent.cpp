#include "MinimaxAgent.h" // объявление Минимакса

#include <limits> // запас для оценки победы и поправки на глубину
#include "Heuristic.h" // оценка позиции на предельной глубине
#include "../game/MoveCandidates.h" // кандидаты в порядке перебора
#include "../game/Rules.h" // проверка победы после пробного хода
#include "../my_except.h" // ошибка при некорректном символе или глубине

MinimaxAgent::MinimaxAgent(Symbol player, int depth) : player(player), depth(depth) {
    if (player != Symbol::X && player != Symbol::O)
        throw InvalidArgument("символ игрока");
    if (depth < 1)
        throw InvalidArgument("глубина Минимакса должна быть не меньше 1");
}

SearchResult MinimaxAgent::ChooseMove(Board &board) const {
    const int initial_count = board.GetCount();
    try {
        return Search(board, player, depth);
    } catch (...) {
        // при исключении в рекурсии на доске могли остаться пробные фигуры
        while (board.GetCount() > initial_count) {
            const int count = board.GetCount();
            try {
                board.Undo();
            } catch (...) {
                // хеш-словарь мог удалить фигуру до ошибки при сжатии
                if (board.GetCount() == count)
                    throw;
            }
        }
        throw;
    }
}

SearchResult MinimaxAgent::Search(Board &board, Symbol turn, int remaining_depth) const {
    const Symbol winner = GetWinner(board);
    if (winner != Symbol::None) {
        // победа ценится выше любой суммы весов на доске
        constexpr auto win_score = std::numeric_limits<std::int64_t>::max() / 2;
        const auto score = win_score + remaining_depth;
        if (winner == player)
            return {.score = score};
        return {.score = -score};
    }
    if (remaining_depth == 0)
        return {.score = EvaluatePosition(board, player)};

    const auto moves = GetOrderedMoveCandidates(board);
    if (moves.empty())
        return {.score = EvaluatePosition(board, player)};

    const bool maximizing = turn == player;
    Symbol next_turn = Symbol::X;
    if (turn == Symbol::X)
        next_turn = Symbol::O;

    SearchResult best;
    for (const Coord &move : moves) {
        board.Place(move, turn);
        const auto child = Search(board, next_turn, remaining_depth - 1);
        board.Undo();

        best.visited_nodes += 1 + child.visited_nodes;
        bool improves = child.score > best.score;
        if (!maximizing)
            improves = child.score < best.score;
        if (!best.move || improves) {
            best.move = move;
            best.score = child.score;
        }
    }
    return best;
}
