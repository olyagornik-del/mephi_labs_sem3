#include <cassert> // assert проверяет ход, оценку и сохранность доски
#include <cstdio> // printf выводит результаты тестов
#include <memory> // std::make_unique создаёт словари для тестовых досок
#include "../../agents/AlphaBetaAgent.h" // поиск с отсечениями
#include "../../agents/MinimaxAgent.h" // полный перебор для сравнения
#include "../../atd/HashDictionary.h" // проверки на хеш-словаре
#include "../../atd/TreeDictionary.h" // проверки на AVL-словаре
#include "../../examples/SamplePositions.h" // готовые позиции для сравнения словарей
#include "../../game/Positions.h" // восстановление доски по истории
#include "../../game/Rules.h" // проверка победы после выбранного хода
#include "../../my_except.h" // исключение для проверки отката при ошибке

template <class SearchAgent, class Storage>
static void testAgentWinsImmediately() {
    Board board(std::make_unique<Storage>());
    for (int x = 0; x < 4; ++x) {
        board.Place({x, -5}, Symbol::X);
        board.Place({x, 0}, Symbol::O);
    }
    board.Place({-1, 0}, Symbol::X);
    const Coord winning_move{4, 0};

    const auto one_step = SearchAgent(Symbol::O, 1).ChooseMove(board);
    const auto two_steps = SearchAgent(Symbol::O, 2).ChooseMove(board);
    assert(one_step.move == winning_move);
    assert(two_steps.move == winning_move);
    assert(two_steps.score == one_step.score + 1);
    assert(board.GetCount() == 9);
    assert(board.IsEmpty(winning_move));

    board.Place(winning_move, Symbol::O);
    assert(GetWinner(board) == Symbol::O);
    const auto finished = SearchAgent(Symbol::X, 1).ChooseMove(board);
    assert(!finished.move);
    assert(finished.score < 0);
    assert(finished.visited_nodes == 0);
    printf("  [OK] testAgentWinsImmediately\n");
}

template <class SearchAgent, class Storage>
static void testAgentBlocksAndRestores() {
    Board board(std::make_unique<Storage>());
    constexpr Coord history[] = {{0, 0}, {-1, 0}, {1, 0}, {-2, 3}, {2, 0}, {1, 3}, {3, 0}};
    for (int i = 0; i < 7; ++i)
        board.Place(history[i], i % 2 == 0 ? Symbol::X : Symbol::O);

    const auto result = SearchAgent(Symbol::O, 2).ChooseMove(board);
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
    printf("  [OK] testAgentBlocksAndRestores\n");
}

template <class SearchAgent, class Storage>
static void testAgentOpeningAndTies() {
    Board board(std::make_unique<Storage>());
    const Coord center{0, 0};
    const auto opening = SearchAgent(Symbol::X, 1).ChooseMove(board);
    assert(opening.move == center);
    assert(opening.score == 0);
    assert(opening.visited_nodes == 1);
    assert(board.GetCount() == 0);

    board.Place(center, Symbol::X);
    const auto reply = SearchAgent(Symbol::O, 1).ChooseMove(board);
    const Coord first_nearby{-1, -1};
    assert(reply.move == first_nearby);
    assert(reply.score == 0);
    assert(reply.visited_nodes == 24);
    assert(board.GetCount() == 1);
    assert(board.GetLastMove() == center);
    printf("  [OK] testAgentOpeningAndTies\n");
}

template <class SearchAgent>
static void testAgentStorageAgreement() {
    const SearchAgent agent(Symbol::O, 2);
    for (const Position &position : GetSamplePositions()) {
        const auto tree = CreatePositionBoard(position, std::make_unique<TreeDictionary<Coord, Symbol>>());
        const auto hash = CreatePositionBoard(position, std::make_unique<HashDictionary<Coord, Symbol, CoordHash>>());
        const auto with_tree = agent.ChooseMove(*tree);
        const auto with_hash = agent.ChooseMove(*hash);
        assert(with_tree.move == with_hash.move);
        assert(with_tree.score == with_hash.score);
        assert(with_tree.visited_nodes == with_hash.visited_nodes);
    }
    printf("  [OK] testAgentStorageAgreement\n");
}

template <class SearchAgent>
static void testAgentRestoresAfterError() {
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
    try { SearchAgent(Symbol::O, 2).ChooseMove(board); }
    catch (const InvalidArgument &) { threw = true; }
    assert(threw);
    assert(board.GetCount() == 1);
    assert(board.GetLastMove() == center);
    assert(board.GetSymbol(center) == Symbol::X);
    printf("  [OK] testAgentRestoresAfterError\n");
}

template <class SearchAgent, class Storage>
static void testAgentWithStorage() {
    testAgentWinsImmediately<SearchAgent, Storage>();
    testAgentBlocksAndRestores<SearchAgent, Storage>();
    testAgentOpeningAndTies<SearchAgent, Storage>();
}

template <class Storage>
static void testAlphaBetaMatchesMinimax() {
    bool saw_cutoff = false;
    for (const Position &position : GetSamplePositions()) {
        int max_depth = 2;
        if (position.id == "pos1_opening")
            max_depth = 3;  // на третьем уровне возможны отсечения у максимума

        for (int depth = 1; depth <= max_depth; ++depth) {
            const auto board = CreatePositionBoard(position, std::make_unique<Storage>());
            const auto minimax = MinimaxAgent(Symbol::O, depth).ChooseMove(*board);
            const auto alpha_beta = AlphaBetaAgent(Symbol::O, depth).ChooseMove(*board);
            assert(alpha_beta.move == minimax.move);
            assert(alpha_beta.score == minimax.score);
            assert(alpha_beta.visited_nodes <= minimax.visited_nodes);
            if (alpha_beta.visited_nodes < minimax.visited_nodes)
                saw_cutoff = true;
        }
    }
    assert(saw_cutoff);
    printf("  [OK] testAlphaBetaMatchesMinimax\n");
}

void testAgentsAll() {
    printf("=== Тесты Минимакса ===\n");
    printf("AVL-словарь\n");
    testAgentWithStorage<MinimaxAgent, TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testAgentWithStorage<MinimaxAgent, HashDictionary<Coord, Symbol, CoordHash>>();
    testAgentStorageAgreement<MinimaxAgent>();
    testAgentRestoresAfterError<MinimaxAgent>();

    printf("=== Тесты альфа-бета-поиска ===\n");
    printf("AVL-словарь\n");
    testAgentWithStorage<AlphaBetaAgent, TreeDictionary<Coord, Symbol>>();
    testAlphaBetaMatchesMinimax<TreeDictionary<Coord, Symbol>>();
    printf("Хеш-словарь\n");
    testAgentWithStorage<AlphaBetaAgent, HashDictionary<Coord, Symbol, CoordHash>>();
    testAlphaBetaMatchesMinimax<HashDictionary<Coord, Symbol, CoordHash>>();
    testAgentStorageAgreement<AlphaBetaAgent>();
    testAgentRestoresAfterError<AlphaBetaAgent>();
    printf("=== Все тесты пройдены! ===\n");
}
