#include "AlphaBetaAgent.h" // объявление альфа-бета-поиска

#include <algorithm> // std::max и std::min обновляют границы поиска
#include <limits> // начальные границы охватывают все оценки
#include "Heuristic.h" // оценка позиции без кандидатов на ход
#include "../game/MoveCandidates.h" // тот же порядок ходов, что у Минимакса
#include "../my_except.h" // ошибка при некорректном символе или глубине

AlphaBetaAgent::AlphaBetaAgent(Symbol player, int depth, std::optional<std::chrono::milliseconds> time_limit):
    Agent(time_limit), player(player), depth(depth) {
    if (player != Symbol::X && player != Symbol::O)
        throw InvalidArgument("символ игрока");
    if (depth < 1)
        throw InvalidArgument("глубина альфа-бета-поиска должна быть не меньше 1");
}

SearchResult AlphaBetaAgent::ChooseMove(Board &board) const {
    const int initial_count = board.GetCount();
    try {
        const auto deadline = StartDeadline();
        const auto result = Search(board, player, depth,
                                   std::numeric_limits<std::int64_t>::min(),
                                   std::numeric_limits<std::int64_t>::max(), deadline);
        CheckDeadline(deadline);
        return result;
    } catch (...) {
        RestoreBoard(board, initial_count);
        throw;
    }
}

SearchResult AlphaBetaAgent::Search(Board &board, Symbol turn, int remaining_depth,
                                    std::int64_t alpha, std::int64_t beta, const Deadline &deadline) const {
    CheckDeadline(deadline);
    const auto leaf_score = GetLeafScore(board, player, remaining_depth);
    if (leaf_score)
        return {.score = *leaf_score};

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
        const auto child = Search(board, next_turn, remaining_depth - 1, alpha, beta, deadline);
        board.Undo();

        best.visited_nodes += 1 + child.visited_nodes;
        bool improves = child.score > best.score;
        if (!maximizing)
            improves = child.score < best.score;
        if (!best.move || improves) {
            best.move = move;
            best.score = child.score;
        }

        // alpha — нижняя граница для максимума, beta — верхняя граница для минимума
        if (maximizing)
            alpha = std::max(alpha, best.score);
        else
            beta = std::min(beta, best.score);
        // остальные ответы уже не улучшат выбор в предыдущих узлах
        if (alpha >= beta)
            break;
    }
    return best;
}
