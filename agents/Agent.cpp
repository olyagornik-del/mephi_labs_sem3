#include "Agent.h" // общий интерфейс и вспомогательные методы поиска

#include <limits> // запас для оценки победы и поправки на глубину
#include "Heuristic.h" // оценка позиции на предельной глубине
#include "../game/Rules.h" // проверка победы после пробного хода

const char *SearchTimeout::what() const noexcept {
    return "истёк лимит времени поиска";
}

Agent::Agent(std::optional<std::chrono::milliseconds> time_limit): time_limit(time_limit) {}

Agent::Deadline Agent::StartDeadline() const {
    if (time_limit)
        return Clock::now() + *time_limit;
    return std::nullopt;
}

void Agent::CheckDeadline(const Deadline &deadline) {
    if (deadline && Clock::now() >= *deadline)
        throw SearchTimeout();
}

std::optional<std::int64_t> Agent::GetLeafScore(const Board &board, Symbol player,
                                               int remaining_depth) {
    const Symbol winner = GetWinner(board);
    if (winner != Symbol::None) {
        // победа ценится выше любой суммы весов на доске
        constexpr auto win_score = std::numeric_limits<std::int64_t>::max() / 2;
        const auto score = win_score + remaining_depth;
        if (winner == player)
            return score;
        return -score;
    }
    if (remaining_depth == 0)
        return EvaluatePosition(board, player);
    return std::nullopt;
}

void Agent::RestoreBoard(Board &board, int initial_count) {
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
}
