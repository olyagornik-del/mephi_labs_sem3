#ifndef LABS_MINIMAXAGENT_H
#define LABS_MINIMAXAGENT_H

#include "Agent.h" // общий интерфейс и результат поиска

class MinimaxAgent final : public Agent {
private:
    Symbol player;
    int depth;

    // оценивает текущую позицию с учётом того, чей ход и сколько ходов ещё проверить
    SearchResult Search(Board &board, Symbol turn, int remaining_depth, const Deadline &deadline) const;

public:
    // запоминает символ агента, глубину в отдельных ходах и необязательный лимит времени
    MinimaxAgent(Symbol player, int depth,
                 std::optional<std::chrono::milliseconds> time_limit = std::nullopt);

    // перебирает варианты до заданной глубины и откатывает пробные ходы
    SearchResult ChooseMove(Board &board) const override;
};

#endif //LABS_MINIMAXAGENT_H
