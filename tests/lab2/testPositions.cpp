#include <cassert> // assert проверяет историю и фигуры после загрузки позиции
#include <cstdio> // printf выводит результаты тестов
#include <memory> // std::make_unique создаёт словарь для новой доски
#include "../../atd/HashDictionary.h" // загрузка позиции на хеш-словарь
#include "../../atd/TreeDictionary.h" // загрузка позиции на AVL-словарь
#include "../../examples/SamplePositions.h" // готовые позиции для проверки
#include "../../game/Positions.h" // восстановление доски по истории
#include "../../game/Rules.h" // GetWinner проверяет, продолжается ли партия
#include "../../my_except.h" // ошибки повторного хода и хода после победы

template <class Storage>
static void testPositionsReplay() {
    const auto positions = GetSamplePositions();
    assert(positions.size() == 3);
    assert(positions[0].id == "pos1_opening" && positions[0].moves.size() == 1);
    assert(positions[1].id == "pos2_midgame" && positions[1].moves.size() == 9);
    assert(positions[2].id == "pos3_tactical" && positions[2].moves.size() == 5);

    for (const Position &position : positions) {
        const auto board = CreatePositionBoard(position, std::make_unique<Storage>());
        const int expected_count = static_cast<int>(position.moves.size());
        assert(board->GetCount() == expected_count);
        assert(board->GetLastMove() == position.moves.back());
        assert(GetWinner(*board) == Symbol::None);

        for (int i = 0; i < expected_count; ++i) {
            const Coord coord = position.moves[i];
            assert(board->GetMoveCoord(i) == coord);
            assert(board->GetSymbol(coord) == (i % 2 == 0 ? Symbol::X : Symbol::O));
        }
    }
    printf("  [OK] testPositionsReplay\n");
}

template <class Storage>
static void testPositionsCompletedAndInvalid() {
    constexpr Coord moves[] = {
        {0, 0}, {0, 10}, {1, 0}, {1, 10}, {2, 0},
        {2, 10}, {3, 0}, {3, 10}, {4, 0}, {4, 10},
    };
    const Position completed{"test_completed", {moves, 9}};
    const auto board = CreatePositionBoard(completed, std::make_unique<Storage>());
    assert(GetWinner(*board) == Symbol::X);

    bool threw = false;
    const Position extra_move{"test_extra_move", moves};
    try { CreatePositionBoard(extra_move, std::make_unique<Storage>()); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);

    constexpr Coord repeated[] = {{0, 0}, {0, 0}};
    const Position duplicate{"test_duplicate", repeated};
    threw = false;
    try { CreatePositionBoard(duplicate, std::make_unique<Storage>()); }
    catch (const AlreadyExists &) { threw = true; }
    assert(threw);
    printf("  [OK] testPositionsCompletedAndInvalid\n");
}

void testPositionsAll() {
    printf("=== Тесты готовых позиций ===\n");
    printf("AVL-словарь\n");
    testPositionsReplay<TreeDictionary<Coord, Symbol>>();
    testPositionsCompletedAndInvalid<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testPositionsReplay<HashDictionary<Coord, Symbol, CoordHash>>();
    testPositionsCompletedAndInvalid<HashDictionary<Coord, Symbol, CoordHash>>();
    printf("=== Все тесты пройдены! ===\n");
}
