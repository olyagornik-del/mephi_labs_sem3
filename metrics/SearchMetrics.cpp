#include "SearchMetrics.h" // объявление замера и формат результата

#include <chrono> // монотонные часы и перевод длительности в миллисекунды

MeasuredSearch MeasureSearch(const Agent &agent, Board &board) {
    using Clock = std::chrono::steady_clock;
    using Milliseconds = std::chrono::duration<double, std::milli>;

    const auto start = Clock::now();
    try {
        const auto result = agent.ChooseMove(board);
        return {result, Milliseconds(Clock::now() - start).count(), false};
    } catch (const SearchTimeout &) {
        return {{}, Milliseconds(Clock::now() - start).count(), true};
    }
}
