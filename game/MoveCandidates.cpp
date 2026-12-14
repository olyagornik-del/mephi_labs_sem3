#include "MoveCandidates.h" // объявление функции генерации ходов

#include <algorithm> // std::sort для порядка ходов и std::max для расстояния
#include <cstdint> // беззнаковое расстояние между крайними координатами
#include "../atd/TreeSet.h" // убирает повторы и отдаёт координаты по порядку

std::vector<Coord> GetMoveCandidates(const Board &board) {
    if (board.GetCount() == 0)
        return {{0, 0}};

    constexpr int radius = 2;
    TreeSet<Coord> candidates;
    for (int i = 0; i < board.GetCount(); ++i) {
        const Coord center = board.GetMoveCoord(i);
        for (int dx = -radius; dx <= radius; ++dx) {
            for (int dy = -radius; dy <= radius; ++dy) {
                const auto neighbor = center.Offset(dx, dy);
                if (neighbor && board.IsEmpty(*neighbor) && !candidates.Contains(*neighbor))
                    candidates.Add(*neighbor);
            }
        }
    }

    std::vector<Coord> moves;
    moves.reserve(candidates.GetCount());
    for (auto it = candidates.GetIterator(); it.HasNext(); it.Next())
        moves.push_back(it.Current());
    return moves;
}

static std::uint64_t AxisDistance(std::int64_t first, std::int64_t second) {
    // вычитаем после приведения, чтобы разность крайних координат поместилась в uint64_t
    const auto left = static_cast<std::uint64_t>(first);
    const auto right = static_cast<std::uint64_t>(second);
    if (first < second)
        return right - left;
    return left - right;
}

static std::uint64_t Distance(const Coord &first, const Coord &second) {
    // один шаг по диагонали тоже стоит один
    return std::max(AxisDistance(first.x, second.x), AxisDistance(first.y, second.y));
}

std::vector<Coord> GetOrderedMoveCandidates(const Board &board) {
    auto moves = GetMoveCandidates(board);
    const auto last_move = board.GetLastMove();
    if (!last_move)
        return moves;

    std::sort(moves.begin(), moves.end(), [&last_move](const Coord &first, const Coord &second) {
        const auto first_distance = Distance(first, *last_move);
        const auto second_distance = Distance(second, *last_move);
        if (first_distance != second_distance)
            return first_distance < second_distance;
        return first < second;
    });
    return moves;
}
