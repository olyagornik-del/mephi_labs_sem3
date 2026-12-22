#include <cassert> // assert сравнивает вычисленные оценки с ожидаемыми
#include <cstdint> // std::int64_t для проверки границы поля
#include <cstdio> // printf выводит результаты тестов
#include <limits> // минимальная и максимальная координаты
#include <memory> // std::make_unique создаёт словарь для доски
#include "../../agents/Heuristic.h" // EvaluatePosition
#include "../../atd/HashDictionary.h" // доска на хеш-словаре
#include "../../atd/TreeDictionary.h" // доска на AVL-словаре
#include "../../examples/SamplePositions.h" // позиции из Python для сравнения оценок
#include "../../game/Positions.h" // восстановление доски по истории
#include "../../my_except.h" // ошибка при оценке за Symbol::None

template <class Storage>
static void testHeuristicWeights() {
    struct Pattern {
        int length;
        int open_ends;
        int score;
    };
    constexpr Pattern patterns[] = {
        {1, 2, 0},
        {2, 0, 0}, {2, 1, 10}, {2, 2, 100},
        {3, 0, 0}, {3, 1, 500}, {3, 2, 5'000},
        {4, 0, 0}, {4, 1, 10'000}, {4, 2, 100'000},
        {5, 0, 1'000'000}, {6, 2, 1'000'000},
    };
    for (const Pattern &pattern : patterns) {
        Board board(std::make_unique<Storage>());
        for (int i = 0; i < pattern.length; ++i)
            board.Place({i, 0}, Symbol::X);
        if (pattern.open_ends < 2)
            board.Place({-1, 0}, Symbol::O);
        if (pattern.open_ends == 0)
            board.Place({pattern.length, 0}, Symbol::O);

        assert(EvaluatePosition(board, Symbol::X) == pattern.score);
        assert(EvaluatePosition(board, Symbol::O) == -pattern.score);
    }
    printf("  [OK] testHeuristicWeights\n");
}

template <class Storage>
static void testHeuristicDirections() {
    constexpr Coord directions[] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (const Coord &step : directions) {
        Board board(std::make_unique<Storage>());
        assert(EvaluatePosition(board, Symbol::X) == 0);

        // ставим середину первой, чтобы оценка не зависела от порядка в истории
        board.Place({-3 + step.x, -3 + step.y}, Symbol::O);
        board.Place({-3, -3}, Symbol::O);
        board.Place({-3 + 2 * step.x, -3 + 2 * step.y}, Symbol::O);
        assert(EvaluatePosition(board, Symbol::O) == 5'000);
    }
    printf("  [OK] testHeuristicDirections\n");
}

template <class Storage>
static void testHeuristicCoordinateLimits() {
    constexpr auto low = std::numeric_limits<std::int64_t>::min();
    constexpr auto high = std::numeric_limits<std::int64_t>::max();
    Board board(std::make_unique<Storage>());
    board.Place({low, 0}, Symbol::X);
    board.Place({low + 1, 0}, Symbol::X);
    assert(EvaluatePosition(board, Symbol::X) == 10);

    board.Place({high, 0}, Symbol::O);
    board.Place({high - 1, 0}, Symbol::O);
    assert(EvaluatePosition(board, Symbol::X) == 0);
    printf("  [OK] testHeuristicCoordinateLimits\n");
}

template <class Storage>
static void testHeuristicSamplePositions() {
    const auto positions = GetSamplePositions();
    // те же позиции оценены функцией evaluate из Python-проекта
    const std::int64_t expected[] = {0, -200, 4'900};
    assert(positions.size() == 3);
    for (int i = 0; i < 3; ++i) {
        const auto board = CreatePositionBoard(positions[i], std::make_unique<Storage>());
        assert(EvaluatePosition(*board, Symbol::X) == expected[i]);
        assert(EvaluatePosition(*board, Symbol::O) == -expected[i]);
    }
    printf("  [OK] testHeuristicSamplePositions\n");
}

template <class Storage>
static void testHeuristicWithStorage() {
    testHeuristicWeights<Storage>();
    testHeuristicDirections<Storage>();
    testHeuristicCoordinateLimits<Storage>();
    testHeuristicSamplePositions<Storage>();
}

void testHeuristicAll() {
    printf("=== Тесты эвристики ===\n");
    printf("AVL-словарь\n");
    testHeuristicWithStorage<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testHeuristicWithStorage<HashDictionary<Coord, Symbol, CoordHash>>();

    Board board(std::make_unique<TreeDictionary<Coord, Symbol>>());
    bool threw = false;
    try { EvaluatePosition(board, Symbol::None); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);
    printf("  [OK] testHeuristicInvalidPlayer\n");
    printf("=== Все тесты пройдены! ===\n");
}
