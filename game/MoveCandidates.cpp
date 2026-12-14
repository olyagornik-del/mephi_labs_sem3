#include "MoveCandidates.h" // объявление функции генерации ходов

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
