#ifndef LABS_ALPHABETAAGENT_H
#define LABS_ALPHABETAAGENT_H

#include "Agent.h" // общий интерфейс и результат поиска

class AlphaBetaAgent final : public Agent {
private:
    Symbol player;
    int depth;

    // оценивает позицию в пределах alpha и beta, чтобы пропускать лишние ветки
    SearchResult Search(Board &board, Symbol turn, int remaining_depth,
                        std::int64_t alpha, std::int64_t beta) const;

public:
    // запоминает символ агента и глубину в отдельных ходах
    AlphaBetaAgent(Symbol player, int depth);

    // выбирает ход с альфа-бета-отсечением и сохраняет исходную позицию
    SearchResult ChooseMove(Board &board) const override;
};

#endif //LABS_ALPHABETAAGENT_H
