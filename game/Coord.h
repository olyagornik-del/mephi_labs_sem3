#ifndef LABS_COORD_H
#define LABS_COORD_H

#include <cstddef> // std::size_t для результата хеширования
#include <cstdint> // std::int64_t для 64-битных координат
#include <functional> // std::hash для хеширования каждого числа
#include <limits> // границы координат при смещении
#include <optional> // смещение может вывести за границу диапазона координат

struct Coord {
    std::int64_t x{};
    std::int64_t y{};

    bool operator==(const Coord &other) const noexcept = default;

    // порядок ключей в дереве: сначала по x, затем по y
    bool operator<(const Coord &other) const noexcept {
        if (x != other.x)
            return x < other.x;
        return y < other.y;
    }

    // возвращает клетку со смещением или пустой результат при выходе за диапазон int64_t
    std::optional<Coord> Offset(std::int64_t dx, std::int64_t dy) const noexcept {
        const auto can_add = [](std::int64_t value, std::int64_t delta) {
            if (delta > 0)
                return value <= std::numeric_limits<std::int64_t>::max() - delta;
            if (delta < 0)
                return value >= std::numeric_limits<std::int64_t>::min() - delta;
            return true;
        };
        if (!can_add(x, dx) || !can_add(y, dy))
            return std::nullopt;
        return Coord{x + dx, y + dy};
    }
};

struct CoordHash {
    std::size_t operator()(const Coord &coord) const noexcept {
        const auto x_hash = std::hash<std::int64_t>{}(coord.x);
        //создай объект для хеширования целых чисел и сразу вызови его с coord.x
        const auto y_hash = std::hash<std::int64_t>{}(coord.y);
        constexpr auto mix = static_cast<std::size_t>(0x9e3779b97f4a7c15ULL);
        // смешиваем биты обеих координат перед выбором корзины
        return x_hash ^ (y_hash + mix + (x_hash << 6) + (x_hash >> 2));
    }
};

#endif //LABS_COORD_H
