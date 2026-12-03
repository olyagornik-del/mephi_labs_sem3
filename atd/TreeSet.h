#ifndef LABS_TREESET_H
#define LABS_TREESET_H

#include <functional> // std::less
#include "../core/AVLTree.h"

// множество на AVL-дереве: элементы без повторов, сам элемент и есть ключ.
// интерфейса ISet нет — реализация одна, переключать не на что (ягни)
template <class T, class Compare = std::less<T>>
class TreeSet {
private:
    AVLTree<T, Compare> tree;

public:
    void Add(const T &item) {
        tree.Insert(item); // уже есть — AlreadyExists из дерева
    }

    bool Contains(const T &item) const {
        return tree.Contains(item);
    }

    void Remove(const T &item) {
        tree.Remove(item); // нет — NotFound из дерева
    }

    int GetCount() const {
        return tree.GetCount();
    }

    bool IsEmpty() const {
        return tree.IsEmpty();
    }

    // используем обход ЛКП внутреннего дерева, чтобы получить элементы по порядку
    typename AVLTree<T, Compare>::Iterator GetIterator() const {
        return tree.GetIterator();
    }

    TreeSet Union(const TreeSet &other) const {
        TreeSet result(*this); // все элементы левого множества уже в результате
        for (auto it = other.GetIterator(); it.HasNext(); it.Next()) {
            // общий элемент уже есть в результате объединения
            if (!result.Contains(it.Current()))
                result.Add(it.Current());
        }
        return result;
    }

    // берём из левого множества только элементы, которые есть и в правом
    TreeSet Intersection(const TreeSet &other) const {
        TreeSet result;
        for (auto it = GetIterator(); it.HasNext(); it.Next()) {
            if (other.Contains(it.Current()))
                result.Add(it.Current());
        }
        return result;
    }

    // для A.Difference(B) оставляем элементы A, которых нет в B
    TreeSet Difference(const TreeSet &other) const {
        TreeSet result;
        for (auto it = GetIterator(); it.HasNext(); it.Next()) {
            if (!other.Contains(it.Current()))
                result.Add(it.Current());
        }
        return result;
    }

    // проверяем, входит ли каждый наш элемент в other; одного пропуска достаточно для false
    bool IsSubsetOf(const TreeSet &other) const {
        for (auto it = GetIterator(); it.HasNext(); it.Next()) {
            if (!other.Contains(it.Current()))
                return false;
        }
        return true;
    }

    bool Equals(const TreeSet &other) const {
        // при равном количестве элементов включения в одну сторону достаточно
        return GetCount() == other.GetCount() && IsSubsetOf(other);
    }
};

#endif //LABS_TREESET_H
