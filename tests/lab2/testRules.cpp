#include <cassert> // assert проверяет, кто выиграл и есть ли пять в ряд
#include <cstdint> // std::int64_t для проверки границ координат
#include <cstdio> // printf выводит результаты тестов
#include <limits> // минимальная и максимальная координаты
#include <memory> // std::make_unique создаёт словарь для доски
#include "../../atd/HashDictionary.h" // доска на хеш-словаре
#include "../../atd/TreeDictionary.h" // доска на AVL-словаре
#include "../../game/Rules.h" // IsWinAt и GetWinner

template <class Storage>
static void testRulesLines() {
    constexpr Coord directions[] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (const Coord &step : directions) {
        Board board(std::make_unique<Storage>());
        const Coord start{-2, -3};
        assert(GetWinner(board) == Symbol::None);
        assert(!IsWinAt(board, start));

        for (int i = 0; i < 4; ++i)
            board.Place({start.x + i * step.x, start.y + i * step.y}, Symbol::X);
        assert(GetWinner(board) == Symbol::None);

        board.Place({start.x + 4 * step.x, start.y + 4 * step.y}, Symbol::X);
        assert(GetWinner(board) == Symbol::X);
        assert(IsWinAt(board, start));
        assert(!IsWinAt(board, {20, 20}));
    }
    printf("  [OK] testRulesLines\n");
}

template <class Storage>
static void testRulesOverlineAndUndo() {
    Board board(std::make_unique<Storage>());
    constexpr int occupied[] = {-2, -1, 1, 2};
    for (const int x : occupied)
        board.Place({x, 0}, Symbol::O);
    assert(GetWinner(board) == Symbol::None);

    board.Place({0, 0}, Symbol::O);
    assert(GetWinner(board) == Symbol::O);
    board.Undo();
    assert(GetWinner(board) == Symbol::None);
    assert(!IsWinAt(board, {0, 0}));

    board.Place({3, 0}, Symbol::O);
    assert(GetWinner(board) == Symbol::None);
    board.Place({0, 0}, Symbol::O);
    assert(GetWinner(board) == Symbol::O);
    assert(IsWinAt(board, {-2, 0}));
    printf("  [OK] testRulesOverlineAndUndo\n");
}

template <class Storage>
static void testRulesOpponentBreaksLine() {
    Board board(std::make_unique<Storage>());
    for (int x = -2; x <= 2; ++x)
        board.Place({x, 0}, x == 0 ? Symbol::O : Symbol::X);
    assert(GetWinner(board) == Symbol::None);
    assert(!IsWinAt(board, {-2, 0}));
    printf("  [OK] testRulesOpponentBreaksLine\n");
}

template <class Storage>
static void testRulesCoordinateLimits() {
    constexpr auto low = std::numeric_limits<std::int64_t>::min();
    constexpr auto high = std::numeric_limits<std::int64_t>::max();
    Board board(std::make_unique<Storage>());
    board.Place({low, 0}, Symbol::X);
    board.Place({low + 1, 0}, Symbol::X);
    for (int i = 0; i < 3; ++i)
        board.Place({high - i, 0}, Symbol::X);
    assert(GetWinner(board) == Symbol::None);
    assert(!IsWinAt(board, {low, 0}));

    board.Place({high - 3, 0}, Symbol::X);
    board.Place({high - 4, 0}, Symbol::X);
    assert(GetWinner(board) == Symbol::X);
    assert(IsWinAt(board, {high, 0}));
    printf("  [OK] testRulesCoordinateLimits\n");
}

template <class Storage>
static void testRulesWithStorage() {
    testRulesLines<Storage>();
    testRulesOverlineAndUndo<Storage>();
    testRulesOpponentBreaksLine<Storage>();
    testRulesCoordinateLimits<Storage>();
}

void testRulesAll() {
    printf("=== Тесты правил победы ===\n");
    printf("AVL-словарь\n");
    testRulesWithStorage<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testRulesWithStorage<HashDictionary<Coord, Symbol, CoordHash>>();
    printf("=== Все тесты пройдены! ===\n");
}
