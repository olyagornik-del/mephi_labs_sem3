#include "MinimaxAgent.h" // объявление Минимакса

#include "Heuristic.h" // оценка позиции без кандидатов на ход
#include "../game/MoveCandidates.h" // кандидаты в порядке перебора
#include "../my_except.h" // ошибка при некорректном символе или глубине

MinimaxAgent::MinimaxAgent(Symbol player, int depth, std::optional<std::chrono::milliseconds> time_limit):
    Agent(time_limit), player(player), depth(depth) {
    if (player != Symbol::X && player != Symbol::O)
        throw InvalidArgument("символ игрока");
    if (depth < 1)
        throw InvalidArgument("глубина Минимакса должна быть не меньше 1");
}

SearchResult MinimaxAgent::ChooseMove(Board &board) const {
    const int initial_count = board.GetCount();
    try {
        const auto deadline = StartDeadline();
        const auto result = Search(board, player, depth, deadline);
        CheckDeadline(deadline);
        return result;
    } catch (...) {
        RestoreBoard(board, initial_count);
        throw;
    }
}

SearchResult MinimaxAgent::Search(Board &board, Symbol turn, int remaining_depth,
                                  const Deadline &deadline) const {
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
        const auto child = Search(board, next_turn, remaining_depth - 1, deadline);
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
