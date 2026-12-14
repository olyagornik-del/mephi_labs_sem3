#ifndef LABS_AGENT_H
#define LABS_AGENT_H

#include <chrono> // монотонный таймер для ограничения поиска
#include <cstdint> // 64-битные числа для оценки и счётчика узлов
#include <exception> // базовый класс ошибки по истечении времени
#include <optional> // у завершённой партии нет следующего хода
#include "../game/Board.h" // доска для пробных ходов и координата результата

struct SearchResult {
    std::optional<Coord> move; //означает «координата, если она есть».
    //Если партия закончилась, следующего хода нет. Поэтому ChooseMove() возвращает пустой move.
    //А на пустой доске ход (0, 0) вполне возможен, и тогда move содержит эту координату.

    std::int64_t score{};
    std::uint64_t visited_nodes{}; // исходную доску в счётчик не включаем
};

class SearchTimeout : public std::exception {
public:
    const char *what() const noexcept override;
};

class Agent {
private:
    std::optional<std::chrono::milliseconds> time_limit;

protected:
    using Clock = std::chrono::steady_clock;
    using Deadline = std::optional<Clock::time_point>;

    // сохраняет лимит на один поиск, если он задан
    explicit Agent(std::optional<std::chrono::milliseconds> time_limit = std::nullopt);

    // вычисляет момент остановки при запуске каждого нового поиска
    Deadline StartDeadline() const;

    // останавливает поиск по истечении лимита, чтобы откатить пробные ходы
    static void CheckDeadline(const Deadline &deadline);

    // возвращает оценку победы или позиции на заданной глубине
    // пустой результат означает, что поиск продолжается
    static std::optional<std::int64_t> GetLeafScore(const Board &board, Symbol player,
                                                    int remaining_depth);

    // снимает пробные ходы, оставшиеся на доске при исключении
    static void RestoreBoard(Board &board, int initial_count);

public:
    // оценивает ходы и возвращает лучший, сохраняя исходную позицию
    virtual SearchResult ChooseMove(Board &board) const = 0;
    virtual ~Agent() = default;
};

#endif //LABS_AGENT_H
