#ifndef LABS_ALPHABETAAGENT_H
#define LABS_ALPHABETAAGENT_H

#include "Agent.h" // общий интерфейс и результат поиска

class AlphaBetaAgent final : public Agent {
private:
    Symbol player;
    int depth;

    // оценивает позицию в пределах alpha и beta, чтобы пропускать лишние ветки
    SearchResult Search(Board &board, Symbol turn, int remaining_depth,
                        std::int64_t alpha, std::int64_t beta, const Deadline &deadline) const;

public:
    // запоминает символ агента, глубину в отдельных ходах и необязательный лимит времени
    AlphaBetaAgent(Symbol player, int depth,
                   std::optional<std::chrono::milliseconds> time_limit = std::nullopt);

    // выбирает ход с альфа-бета-отсечением и сохраняет исходную позицию
    SearchResult ChooseMove(Board &board) const override;
};

#endif //LABS_ALPHABETAAGENT_H
