#include "HashView.h" // объявление области схемы
#include "DictionaryCard.h" // одинаковая карточка ключа и значения для обеих схем

#include <algorithm> // std::max для самой длинной цепочки
#include <wx/dcclient.h> // wxPaintDC рисует содержимое окна

namespace {
constexpr int margin = 20;
constexpr int bucket_width = 100;
constexpr int row_step = 76;
constexpr int gap = 28;
constexpr int scroll_step = 12;

void DrawArrow(wxDC &dc, int from_x, int to_x, int y) {
    dc.DrawLine(from_x, y, to_x, y);
    dc.DrawLine(to_x - 5, y - 4, to_x, y);
    dc.DrawLine(to_x - 5, y + 4, to_x, y);
}
}

HashView::HashView(wxWindow *parent):
    wxScrolledWindow(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                     wxHSCROLL | wxVSCROLL | wxBORDER_SIMPLE) {
    SetMinSize(wxSize(340, 310));
    SetScrollRate(scroll_step, scroll_step);
    Bind(wxEVT_PAINT, &HashView::OnPaint, this);
}

void HashView::ShowTable(const HashDictionary<int, std::string> &dictionary,
                         std::optional<int> selected_key) {
    highlighted_key = selected_key;
    rows.clear();
    int bucket_count = dictionary.GetCapacity();
    rows.resize(bucket_count);
    int longest = 0;
    int selected_row = -1;
    for (int bucket = 0; bucket < bucket_count; bucket++) {
        // берём записи из текущих корзин, в том числе после рехеширования
        dictionary.VisitBucket(bucket, [&](const auto &entry) {
            rows[bucket].push_back({entry.key, wxString::FromUTF8(entry.value)});
            if (selected_key && entry.key == *selected_key)
                selected_row = bucket;
        });
        longest = std::max(longest, static_cast<int>(rows[bucket].size()));
    }

    int width = 2 * margin + bucket_width + std::max(1, longest) * (gap + DictionaryCard::width);
    SetVirtualSize(width, 2 * margin + bucket_count * row_step);
    if (selected_row >= 0) {
        // при поиске или вставке сразу показываем строку подсвеченной корзины
        int row_top = margin + selected_row * row_step;
        int visible_top = GetViewStart().y * scroll_step;
        if (row_top < visible_top ||
            row_top + DictionaryCard::height > visible_top + GetClientSize().GetHeight())
            Scroll(-1, row_top / scroll_step);
    }
    Refresh();
}

void HashView::OnPaint(wxPaintEvent &) {
    wxPaintDC dc(this);
    PrepareDC(dc); // сдвигаем координаты рисунка при прокрутке
    dc.SetBackground(wxBrush(wxColour(248, 250, 252)));
    dc.Clear();
    dc.SetTextForeground(wxColour(30, 41, 59));
    wxFont font = GetFont();
    dc.SetFont(font);

    for (int bucket = 0; bucket < static_cast<int>(rows.size()); bucket++) {
        int top = margin + bucket * row_step;
        int middle = top + DictionaryCard::height / 2;
        dc.SetPen(wxPen(wxColour(148, 163, 184)));
        dc.SetBrush(wxBrush(wxColour(226, 232, 240)));
        dc.DrawRoundedRectangle(margin, top, bucket_width, DictionaryCard::height, 8);
        wxString label = wxString::FromUTF8("Корзина ") + wxString::Format("%d", bucket);
        wxSize label_size = dc.GetTextExtent(label);
        dc.DrawText(label, margin + (bucket_width - label_size.GetWidth()) / 2,
                    middle - label_size.GetHeight() / 2);

        int previous_right = margin + bucket_width;
        if (rows[bucket].empty()) {
            wxString empty = wxString::FromUTF8("пусто");
            dc.DrawText(empty, previous_right + gap, middle - dc.GetTextExtent(empty).GetHeight() / 2);
        }
        for (const Card &card : rows[bucket]) {
            int card_x = previous_right + gap;
            dc.SetPen(wxPen(wxColour(100, 116, 139), 2));
            DrawArrow(dc, previous_right, card_x - 3, middle);
            DictionaryCard::Draw(dc, wxPoint(card_x, top), font, card.key, card.value,
                                 highlighted_key && card.key == *highlighted_key);
            previous_right = card_x + DictionaryCard::width;
        }
    }
}
