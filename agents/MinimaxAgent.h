#ifndef LABS_MINIMAXAGENT_H
#define LABS_MINIMAXAGENT_H

#include "Agent.h" // общий интерфейс и результат поиска

class MinimaxAgent final : public Agent {
private:
    Symbol player;
    int depth;

    // оценивает текущую позицию с учётом того, чей ход и сколько ходов ещё проверить
    SearchResult Search(Board &board, Symbol turn, int remaining_depth) const;

public:
    // запоминает символ агента и глубину в отдельных ходах
    MinimaxAgent(Symbol player, int depth);

    // перебирает варианты до заданной глубины и откатывает пробные ходы
    SearchResult ChooseMove(Board &board) const override;
};

#endif //LABS_MINIMAXAGENT_H
