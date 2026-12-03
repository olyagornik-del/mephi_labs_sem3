#include <cassert> // assert
#include <cstdio> //printf
#include <string>
#include <utility> // std::pair

#include "../../atd/TreeSet.h"

void testTreeSetEmpty() {
    TreeSet<int> Set;
    assert(Set.IsEmpty());
    assert(Set.GetCount() == 0);
    assert(!Set.Contains(1));

    bool threw = false;
    try { Set.Remove(1); } catch (const NotFound&) { threw = true; }
    assert(threw);

    printf("  [OK] testTreeSetEmpty\n");
}

void testTreeSetAddContainsRemove() {
    TreeSet<int> Set;
    Set.Add(5);
    Set.Add(1);
    Set.Add(9);
    assert(Set.GetCount() == 3);
    assert(Set.Contains(1) && Set.Contains(5) && Set.Contains(9));
    assert(!Set.Contains(4));

    Set.Remove(5);
    assert(!Set.Contains(5));
    assert(Set.GetCount() == 2);

    printf("  [OK] testTreeSetAddContainsRemove\n");
}

void testTreeSetDuplicate() {
    // во множестве нет повторов — повторное добавление это ошибка
    TreeSet<std::string> Set;
    Set.Add("кот");
    bool threw = false;
    try { Set.Add("кот"); } catch (const AlreadyExists&) { threw = true; }
    assert(threw);
    assert(Set.GetCount() == 1);

    printf("  [OK] testTreeSetDuplicate\n");
}

void testTreeSetPairs() {
    // множество клеток (как будущие ходы-кандидаты); у std::pair уже есть <
    TreeSet<std::pair<int, int>> Cells;
    Cells.Add({0, 0});
    Cells.Add({-2, 1});
    Cells.Add({1, -2});
    assert(Cells.Contains({-2, 1}));
    assert(!Cells.Contains({1, -1}));
    Cells.Remove({0, 0});
    assert(Cells.GetCount() == 2);

    printf("  [OK] testTreeSetPairs\n");
}

void testTreeSetCopy() {
    TreeSet<int> Set;
    Set.Add(1);
    TreeSet<int> Copy(Set);
    Copy.Add(2);
    assert(!Set.Contains(2) && Copy.Contains(2));

    printf("  [OK] testTreeSetCopy\n");
}

void testTreeSetOperations() {
    TreeSet<std::pair<int, int>> A;
    A.Add({0, 0});
    A.Add({1, 0});
    TreeSet<std::pair<int, int>> B;
    B.Add({1, 0});
    B.Add({2, 0});

    // общая клетка попадает в объединение только один раз
    auto Combined = A.Union(B);
    assert(Combined.GetCount() == 3);
    assert(Combined.Contains({0, 0}) && Combined.Contains({1, 0}) && Combined.Contains({2, 0}));
    assert(A.IsSubsetOf(Combined) && B.IsSubsetOf(Combined));

    auto Common = A.Intersection(B);
    assert(Common.GetCount() == 1 && Common.Contains({1, 0}));
    assert(Common.IsSubsetOf(A) && Common.IsSubsetOf(B));

    // при перестановке аргументов разности остаётся другая клетка
    auto OnlyA = A.Difference(B);
    auto OnlyB = B.Difference(A);
    assert(OnlyA.GetCount() == 1 && OnlyA.Contains({0, 0}));
    assert(OnlyB.GetCount() == 1 && OnlyB.Contains({2, 0}));
    assert(A.GetCount() == 2 && B.GetCount() == 2);
    assert(!A.IsSubsetOf(B) && !A.Equals(B));

    printf("  [OK] testTreeSetOperations\n");
}

void testTreeSetEmptyAndEqualOperations() {
    TreeSet<int> Empty;
    TreeSet<int> A;
    A.Add(1);
    A.Add(2);
    TreeSet<int> B;
    B.Add(2);
    B.Add(1);

    // равенство зависит от элементов, порядок вставки может отличаться
    assert(A.Equals(B) && B.Equals(A));
    assert(A.Union(B).Equals(A));
    assert(A.Intersection(B).Equals(A));
    assert(A.Difference(B).IsEmpty());
    assert(Empty.IsSubsetOf(A) && !A.IsSubsetOf(Empty));
    assert(A.Union(Empty).Equals(A) && Empty.Union(A).Equals(A));
    assert(A.Intersection(Empty).IsEmpty() && Empty.Difference(A).IsEmpty());
    assert(A.Difference(Empty).Equals(A));

    // непересекающиеся множества: общих элементов нет, разность оставляет A
    TreeSet<int> Other;
    Other.Add(3);
    assert(A.Intersection(Other).IsEmpty());
    assert(A.Difference(Other).Equals(A));

    printf("  [OK] testTreeSetEmptyAndEqualOperations\n");
}

void testTreeSetAll() {
    printf("=== Тесты TreeSet ===\n");
    testTreeSetEmpty();
    testTreeSetAddContainsRemove();
    testTreeSetDuplicate();
    testTreeSetPairs();
    testTreeSetCopy();
    testTreeSetOperations();
    testTreeSetEmptyAndEqualOperations();
    printf("=== Все тесты пройдены! ===\n\n");
}
