#include <cassert> // assert сверяет результат с ожидаемым
#include <cstdint> // std::int64_t для проверки крайних координат
#include <cstdio> // printf выводит результаты тестов
#include <limits> // std::numeric_limits даёт минимальную и максимальную координаты
#include <memory> // std::make_unique создаёт словарь для доски
#include <utility> // std::move передаёт словарь в конструктор доски
#include "../../atd/HashDictionary.h" // хранилище на хеш-таблице для тестов
#include "../../atd/TreeDictionary.h" // хранилище на AVL-дереве для тестов
#include "../../game/Board.h" // класс, который проверяют тесты
#include "../../my_except.h" // типы ошибок, которые должны возникать в тестах

static void testBoardCoordinates() {
    using Coordinate = std::int64_t;
    const Coord first{std::numeric_limits<Coordinate>::min(), -1};
    const Coord second{std::numeric_limits<Coordinate>::min(), 1};
    const Coord third{std::numeric_limits<Coordinate>::max(), -1};
    const Coord same = first;

    assert(first == same);
    assert(!(first == second));
    assert(!(first == third));
    assert(first < second);
    assert(second < third);
    assert(!(same < first));
    assert(CoordHash{}(first) == CoordHash{}(same));
    printf("  [OK] testBoardCoordinates\n");
}

template <class Storage>
static void testBoardPlaceAndUndo() {
    Board board(std::make_unique<Storage>());
    const Coord first{-2, 3};
    const Coord second{-2, 4};
    const Coord third{3, -2};
    assert(board.GetCount() == 0);
    assert(!board.GetLastMove());
    assert(board.GetSymbol(first) == Symbol::None);
    assert(board.IsEmpty(first));

    board.Place(first, Symbol::X);
    board.Place(second, Symbol::O);
    board.Place(third, Symbol::X);
    assert(board.GetCount() == 3);
    assert(board.GetMoveCoord(0) == first);
    assert(board.GetMoveCoord(1) == second);
    assert(board.GetMoveCoord(2) == third);
    assert(board.GetLastMove() == third);
    assert(!board.IsEmpty(first));
    assert(board.GetSymbol(first) == Symbol::X);
    assert(board.GetSymbol(second) == Symbol::O);
    assert(board.GetSymbol(third) == Symbol::X);

    const Coord undone = board.Undo();
    assert(undone == third);
    assert(board.GetCount() == 2);
    assert(board.IsEmpty(third));
    assert(board.GetLastMove() == second);

    board.Place(third, Symbol::O);
    assert(board.GetSymbol(third) == Symbol::O);
    board.Undo();
    board.Undo();
    const Coord last_remaining = board.Undo();
    assert(last_remaining == first);
    assert(board.GetCount() == 0);
    assert(!board.GetLastMove());
    assert(board.IsEmpty(first));
    assert(board.IsEmpty(second));
    assert(board.IsEmpty(third));
    printf("  [OK] testBoardPlaceAndUndo\n");
}

template <class Storage>
static void testBoardErrors() {
    Board board(std::make_unique<Storage>());
    const Coord occupied{0, 0};
    const Coord free{1, 0};

    bool threw = false;
    try { board.Undo(); }
    catch (const OutOfRange &) { threw = true; }
    assert(threw);

    board.Place(occupied, Symbol::X);
    threw = false;
    try { board.Place(occupied, Symbol::O); }
    catch (const AlreadyExists &) { threw = true; }
    assert(threw);

    threw = false;
    try { board.Place(free, Symbol::None); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);

    threw = false;
    try { board.GetMoveCoord(-1); }
    catch (const OutOfRange &) { threw = true; }
    assert(threw);

    threw = false;
    try { board.GetMoveCoord(1); }
    catch (const OutOfRange &) { threw = true; }
    assert(threw);

    assert(board.GetCount() == 1);
    assert(board.GetLastMove() == occupied);
    assert(board.GetMoveCoord(0) == occupied);
    assert(board.GetSymbol(occupied) == Symbol::X);
    assert(board.IsEmpty(free));
    printf("  [OK] testBoardErrors\n");
}

template <class Storage>
static void testBoardStorage() {
    bool threw = false;
    try { Board invalid(nullptr); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);

    auto storage = std::make_unique<Storage>();
    storage->Add(Coord{0, 0}, Symbol::X);
    threw = false;
    try { Board invalid(std::move(storage)); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);
    printf("  [OK] testBoardStorage\n");
}

template <class Storage>
static void testBoardHistoryAfterGrowth() {
    Board board(std::make_unique<Storage>());
    constexpr int move_count = 64;

    for (int i = 0; i < move_count; i++)
        board.Place(Coord{i, -i}, i % 2 == 0 ? Symbol::X : Symbol::O);

    assert(board.GetCount() == move_count);
    for (int i = 0; i < move_count; i++) {
        const Coord coord{i, -i};
        assert(board.GetMoveCoord(i) == coord);
        assert(board.GetSymbol(coord) == (i % 2 == 0 ? Symbol::X : Symbol::O));
    }

    for (int i = move_count - 1; i >= 0; i--) {
        const Coord coord{i, -i};
        const Coord undone = board.Undo();
        assert(undone == coord);
        assert(board.IsEmpty(coord));
        assert(board.GetCount() == i);
    }

    assert(!board.GetLastMove());
    printf("  [OK] testBoardHistoryAfterGrowth\n");
}

template <class Storage>
static void testBoardWithStorage() {
    testBoardStorage<Storage>();
    testBoardPlaceAndUndo<Storage>();
    testBoardErrors<Storage>();
    testBoardHistoryAfterGrowth<Storage>();
}

void testBoardAll() {
    printf("=== Тесты доски ===\n");
    testBoardCoordinates();

    printf("AVL-словарь\n");
    testBoardWithStorage<TreeDictionary<Coord, Symbol>>();

    printf("Хеш-словарь\n");
    testBoardWithStorage<HashDictionary<Coord, Symbol, CoordHash>>();

    printf("=== Все тесты пройдены! ===\n");
}
