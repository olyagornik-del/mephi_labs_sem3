#include "TreeView.h" // объявление области схемы
#include "DictionaryCard.h" // общая отрисовка ключа и значения

#include <algorithm> // std::max для габаритов схемы
#include <unordered_map> // позиция карточки по ключу
#include <wx/dcclient.h> // wxPaintDC рисует содержимое окна

namespace {
constexpr int margin = 20;
constexpr int card_width = DictionaryCard::width;
constexpr int card_height = DictionaryCard::height;
constexpr int column_step = 128;
constexpr int row_step = 86;
}

TreeView::TreeView(wxWindow *parent):
    wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                     wxHSCROLL | wxVSCROLL | wxBORDER_SIMPLE) {
    SetMinSize(wxSize(340, 310));
    SetScrollRate(12, 12);
    Bind(wxEVT_PAINT, &TreeView::OnPaint, this);
}

void TreeView::ShowTree(const TreeDictionary<int, std::string> &dictionary,
                        std::optional<int> selected_key) {
    highlighted_key = selected_key;
    cards.clear();
    int rows = 0;
    // сохраняем данные для рисования, чтобы карточки не хранили указатели на узлы дерева
    dictionary.VisitStructure([&](const auto &entry, const auto *parent, int depth) {
        std::optional<int> parent_key;
        if (parent != nullptr)
            parent_key = parent->key;
        cards.push_back({entry.key, wxString::FromUTF8(entry.value), parent_key, depth});
        rows = std::max(rows, depth + 1);
    });

    if (cards.empty()) {
        SetVirtualSize(0, 0);
    } else {
        int width = 2 * margin + (static_cast<int>(cards.size()) - 1) * column_step + card_width;
        int height = 2 * margin + (rows - 1) * row_step + card_height;
        SetVirtualSize(width, height);
    }
    Refresh();
}

wxPoint TreeView::GetCardPosition(int index, int depth) const {
    int content_width = (static_cast<int>(cards.size()) - 1) * column_step + card_width;
    int left = std::max(margin, (GetClientSize().GetWidth() - content_width) / 2);
    // у каждой карточки своя колонка, поэтому соседние узлы не перекрываются
    return wxPoint(left + index * column_step, margin + depth * row_step);
}

void TreeView::OnPaint(wxPaintEvent &) {
    wxPaintDC dc(this);
    PrepareDC(dc); // учитываем положение полос прокрутки
    dc.SetBackground(wxBrush(wxColour(248, 250, 252)));
    dc.Clear();
    dc.SetTextForeground(wxColour(30, 41, 59));
    if (cards.empty()) {
        dc.DrawText(wxString::FromUTF8("AVL-дерево пока пустое."), margin, margin);
        return;
    }

    std::unordered_map<int, wxPoint> positions;
    for (int i = 0; i < static_cast<int>(cards.size()); i++)
        positions.emplace(cards[i].key, GetCardPosition(i, cards[i].depth));

    // сначала линии, чтобы карточки рисовались поверх их концов
    dc.SetPen(wxPen(wxColour(100, 116, 139), 2));
    for (const Card &card : cards) {
        if (card.parent_key) {
            wxPoint parent = positions.at(*card.parent_key);
            wxPoint child = positions.at(card.key);
            dc.DrawLine(parent.x + card_width / 2, parent.y + card_height,
                        child.x + card_width / 2, child.y);
        }
    }

    wxFont font = GetFont();
    for (const Card &card : cards) {
        bool highlighted = highlighted_key && card.key == *highlighted_key;
        DictionaryCard::Draw(dc, positions.at(card.key), font, card.key, card.value, highlighted);
    }
}
