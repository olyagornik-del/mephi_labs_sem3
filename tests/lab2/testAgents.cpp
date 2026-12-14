#include <cassert> // assert проверяет ход, оценку и сохранность доски
#include <cstdio> // printf выводит результаты тестов
#include <memory> // std::make_unique создаёт словари для тестовых досок
#include "../../agents/MinimaxAgent.h" // алгоритм выбора хода
#include "../../atd/HashDictionary.h" // проверки на хеш-словаре
#include "../../atd/TreeDictionary.h" // проверки на AVL-словаре
#include "../../game/Positions.h" // готовые позиции для сравнения словарей
#include "../../game/Rules.h" // проверка победы после выбранного хода
#include "../../my_except.h" // исключение для проверки отката при ошибке

template <class Storage>
static void testMinimaxWinsImmediately() {
    Board board(std::make_unique<Storage>());
    for (int x = 0; x < 4; ++x) {
        board.Place({x, -5}, Symbol::X);
        board.Place({x, 0}, Symbol::O);
    }
    board.Place({-1, 0}, Symbol::X);
    const Coord winning_move{4, 0};

    const auto one_step = MinimaxAgent(Symbol::O, 1).ChooseMove(board);
    const auto two_steps = MinimaxAgent(Symbol::O, 2).ChooseMove(board);
    assert(one_step.move == winning_move);
    assert(two_steps.move == winning_move);
    assert(two_steps.score == one_step.score + 1);
    assert(board.GetCount() == 9);
    assert(board.IsEmpty(winning_move));

    board.Place(winning_move, Symbol::O);
    assert(GetWinner(board) == Symbol::O);
    const auto finished = MinimaxAgent(Symbol::X, 1).ChooseMove(board);
    assert(!finished.move);
    assert(finished.score < 0);
    assert(finished.visited_nodes == 0);
    printf("  [OK] testMinimaxWinsImmediately\n");
}

template <class Storage>
static void testMinimaxBlocksAndRestores() {
    Board board(std::make_unique<Storage>());
    constexpr Coord history[] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 3}, {2, 0}, {1, 3}, {3, 0}};
    for (int i = 0; i < 7; ++i)
        board.Place(history[i], i % 2 == 0 ? Symbol::X : Symbol::O);

    const auto result = MinimaxAgent(Symbol::O, 2).ChooseMove(board);
    const Coord threatened{4, 0};
    assert(result.move == threatened);
    assert(result.visited_nodes > 1);
    assert(board.GetCount() == 7);
    assert(board.GetLastMove() == history[6]);
    assert(board.IsEmpty(threatened));
    for (int i = 0; i < 7; ++i) {
        assert(board.GetMoveCoord(i) == history[i]);
        assert(board.GetSymbol(history[i]) == (i % 2 == 0 ? Symbol::X : Symbol::O));
    }
    printf("  [OK] testMinimaxBlocksAndRestores\n");
}

template <class Storage>
static void testMinimaxOpeningAndTies() {
    Board board(std::make_unique<Storage>());
    const Coord center{0, 0};
    const auto opening = MinimaxAgent(Symbol::X, 1).ChooseMove(board);
    assert(opening.move == center);
    assert(opening.score == 0);
    assert(opening.visited_nodes == 1);
    assert(board.GetCount() == 0);

    board.Place(center, Symbol::X);
    const auto reply = MinimaxAgent(Symbol::O, 1).ChooseMove(board);
    const Coord first_nearby{-1, -1};
    assert(reply.move == first_nearby);
    assert(reply.score == 0);
    assert(reply.visited_nodes == 24);
    assert(board.GetCount() == 1);
    assert(board.GetLastMove() == center);
    printf("  [OK] testMinimaxOpeningAndTies\n");
}

static void testMinimaxStorageAgreement() {
    const MinimaxAgent agent(Symbol::O, 2);
    for (const Position &position : GetSamplePositions()) {
        const auto tree = CreatePositionBoard(position, std::make_unique<TreeDictionary<Coord, Symbol>>());
        const auto hash = CreatePositionBoard(position, std::make_unique<HashDictionary<Coord, Symbol, CoordHash>>());
        const auto with_tree = agent.ChooseMove(*tree);
        const auto with_hash = agent.ChooseMove(*hash);
        assert(with_tree.move == with_hash.move);
        assert(with_tree.score == with_hash.score);
        assert(with_tree.visited_nodes == with_hash.visited_nodes);
    }
    printf("  [OK] testMinimaxStorageAgreement\n");
}

static void testMinimaxRestoresAfterError() {
    class FailingDictionary : public TreeDictionary<Coord, Symbol> {
    public:
        void Add(const Coord &coord, const Symbol &symbol) override {
            TreeDictionary<Coord, Symbol>::Add(coord, symbol);
            // имитируем ошибку словаря после того, как фигура уже добавлена
            if (GetCount() == 3)
                throw InvalidArgument("сбой при пробном ходе");
        }
    };

    Board board(std::make_unique<FailingDictionary>());
    const Coord center{0, 0};
    board.Place(center, Symbol::X);
    bool threw = false;
    try { MinimaxAgent(Symbol::O, 2).ChooseMove(board); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);
    assert(board.GetCount() == 1);
    assert(board.GetLastMove() == center);
    assert(board.GetSymbol(center) == Symbol::X);
    printf("  [OK] testMinimaxRestoresAfterError\n");
}

template <class Storage>
static void testMinimaxWithStorage() {
    testMinimaxWinsImmediately<Storage>();
    testMinimaxBlocksAndRestores<Storage>();
    testMinimaxOpeningAndTies<Storage>();
}

void testAgentsAll() {
    printf("=== Тесты Минимакса ===\n");
    printf("AVL-словарь\n");
    testMinimaxWithStorage<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testMinimaxWithStorage<HashDictionary<Coord, Symbol, CoordHash>>();
    testMinimaxStorageAgreement();
    testMinimaxRestoresAfterError();
    printf("=== Все тесты пройдены! ===\n");
}
