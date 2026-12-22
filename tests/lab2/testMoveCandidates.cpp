#include <cassert> // assert сравнивает список ходов с ожидаемыми клетками
#include <cstdint> // std::int64_t для крайних координат
#include <cstdio> // printf выводит результаты тестов
#include <limits> // минимальная и максимальная координаты
#include <memory> // std::make_unique создаёт словарь для доски
#include <vector> // ожидаемые списки ходов
#include "../../atd/HashDictionary.h" // доска на хеш-словаре
#include "../../atd/TreeDictionary.h" // доска на AVL-словаре
#include "../../agents/MoveCandidates.h" // GetMoveCandidates

template <class Storage>
static void testCandidatesOpeningAndUndo() {
    Board board(std::make_unique<Storage>());
    const std::vector<Coord> opening{{0, 0}};
    assert(GetMoveCandidates(board) == opening);

    const Coord center{-3, 2};
    board.Place(center, Symbol::X);
    std::vector<Coord> expected;
    for (int x = -5; x <= -1; ++x) {
        for (int y = 0; y <= 4; ++y) {
            const Coord coord{x, y};
            if (coord != center)
                expected.push_back(coord);
        }
    }
    assert(GetMoveCandidates(board) == expected);
    board.Undo();
    assert(GetMoveCandidates(board) == opening);
    printf("  [OK] testCandidatesOpeningAndUndo\n");
}

template <class Storage>
static void testCandidatesOverlappingWindows() {
    Board board(std::make_unique<Storage>());
    const Coord first{0, 0};
    const Coord second{1, 0};
    board.Place(first, Symbol::X);
    board.Place(second, Symbol::O);

    std::vector<Coord> expected;
    for (int x = -2; x <= 3; ++x) {
        for (int y = -2; y <= 2; ++y) {
            const Coord coord{x, y};
            if (coord != first && coord != second)
                expected.push_back(coord);
        }
    }
    assert(GetMoveCandidates(board) == expected);
    assert(board.GetCount() == 2);
    assert(board.GetLastMove() == second);
    printf("  [OK] testCandidatesOverlappingWindows\n");
}

template <class Storage>
static void testCandidatesCoordinateLimits() {
    constexpr auto low = std::numeric_limits<std::int64_t>::min();
    constexpr auto high = std::numeric_limits<std::int64_t>::max();
    Board board(std::make_unique<Storage>());
    board.Place({high, low}, Symbol::X);
    const std::vector<Coord> expected{
        {high - 2, low}, {high - 2, low + 1}, {high - 2, low + 2},
        {high - 1, low}, {high - 1, low + 1}, {high - 1, low + 2},
        {high, low + 1}, {high, low + 2},
    };
    assert(GetMoveCandidates(board) == expected);
    printf("  [OK] testCandidatesCoordinateLimits\n");
}

template <class Storage>
static void testCandidatesOrderAtCoordinateLimits() {
    constexpr auto low = std::numeric_limits<std::int64_t>::min();
    constexpr auto high = std::numeric_limits<std::int64_t>::max();
    Board board(std::make_unique<Storage>());
    board.Place({low, low}, Symbol::X);
    board.Place({high, high}, Symbol::O);
    const auto moves = GetOrderedMoveCandidates(board);
    const Coord closest{high - 1, high - 1};
    assert(moves.size() == 16);
    assert(moves.front() == closest);
    printf("  [OK] testCandidatesOrderAtCoordinateLimits\n");
}

template <class Storage>
static void testCandidatesWithStorage() {
    testCandidatesOpeningAndUndo<Storage>();
    testCandidatesOverlappingWindows<Storage>();
    testCandidatesCoordinateLimits<Storage>();
    testCandidatesOrderAtCoordinateLimits<Storage>();
}

void testMoveCandidatesAll() {
    printf("=== Тесты генератора ходов ===\n");
    printf("AVL-словарь\n");
    testCandidatesWithStorage<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testCandidatesWithStorage<HashDictionary<Coord, Symbol, CoordHash>>();
    printf("=== Все тесты пройдены! ===\n");
}
