#ifndef LABS_SEARCHMETRICS_H
#define LABS_SEARCHMETRICS_H

#include "../agents/Agent.h" // общий интерфейс агента и результат поиска

struct MeasuredSearch {
    SearchResult result;
    double milliseconds{};
    bool timed_out{};
};

// замеряет время одного вызова ChooseMove, отмечая остановку по лимиту времени
MeasuredSearch MeasureSearch(const Agent &agent, Board &board);

#endif //LABS_SEARCHMETRICS_H
