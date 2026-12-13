#include "Board.h" // объявление класса и его методов

#include <limits> // std::numeric_limits для проверки предела длины истории
#include <utility> // std::move передаёт словарь доске
#include "../my_except.h" // ошибки ввода и отмены хода

Board::Board(std::unique_ptr<IDictionary<Coord, Symbol>> storage):
    cells(std::move(storage)) {
    if (!cells || cells->GetCount() != 0)
        throw InvalidArgument("доске нужен пустой словарь");
}

Symbol Board::GetSymbol(const Coord &coord) const {
    if (IsEmpty(coord))
        return Symbol::None;
    return cells->Get(coord);
}

bool Board::IsEmpty(const Coord &coord) const {
    return !cells->ContainsKey(coord);
}

void Board::Place(const Coord &coord, Symbol symbol) {
    if (symbol != Symbol::X && symbol != Symbol::O)
        throw InvalidArgument("можно поставить только X или O");

    const int move_index = GetCount();
    // проверяем предел int заранее, чтобы move_index + 1 не вызвало переполнение
    if (move_index == std::numeric_limits<int>::max())
        throw OutOfRange("история ходов достигла предельного размера");

    // сначала готовим место в истории, чтобы при сбое выделения сохранить позицию
    history.Resize(move_index + 1);
    history.Set(move_index, coord);
    try {
        cells->Add(coord, symbol);
    } catch (...) {
        // дубликат не добавится, а при сбое перестройки хеша запись уже могла появиться
        history.Resize(cells->GetCount());
        throw;
    }
}

Coord Board::Undo() {
    const int last_index = GetCount() - 1;
    if (last_index < 0)
        throw OutOfRange("на пустой доске нечего отменять");

    const Coord last = GetMoveCoord(last_index);
    try {
        cells->Remove(last);
    } catch (...) {
        // словарь мог удалить запись до попытки сжать хеш-таблицу
        history.Resize(cells->GetCount());
        throw;
    }
    history.Resize(last_index);
    return last;
}

std::optional<Coord> Board::GetLastMove() const {
    if (GetCount() == 0)
        return std::nullopt;
    return GetMoveCoord(GetCount() - 1);
}

int Board::GetCount() const {
    return history.GetSize();
}

Coord Board::GetMoveCoord(int index) const {
    return history.Get(index);
}
