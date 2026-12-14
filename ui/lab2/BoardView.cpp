#include "BoardView.h" // объявление поля и его обработчиков

#include <algorithm> // выбирает ширину карточки по длине текста
#include <utility> // std::move передаёт обработчик клика виджету
#include <wx/dcbuffer.h> // буферизованная отрисовка поля без мерцания
#include <wx/font.h> // размеры и начертание текста результата

namespace {
struct Grid {
    wxSize size;
    int step;
    wxPoint center_cell; // левый верхний угол центральной клетки в пикселях

    Grid(const wxSize &size, int step):
        size(size), step(step),
        center_cell((size.x - step) / 2, (size.y - step) / 2) {}

    static int CellIndex(int distance, int step) {
        // слева и сверху округляем вниз, чтобы получить индекс соседней клетки
        if (distance < 0)
            distance -= step - 1;
        return distance / step;
    }

    wxPoint FirstCell() const {
        return wxPoint(center_cell.x + CellIndex(-center_cell.x, step) * step,
                       center_cell.y + CellIndex(-center_cell.y, step) * step);
    }

    std::optional<Coord> GetCoord(const wxPoint &pixel, const Coord &center) const {
        return center.Offset(CellIndex(pixel.x - center_cell.x, step),
                             CellIndex(pixel.y - center_cell.y, step));
    }
};
}

BoardView::BoardView(wxWindow *parent, std::function<void(const Coord &)> on_cell_click):
    wxPanel(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize, wxBORDER_SIMPLE),
    on_cell_click(std::move(on_cell_click)) {
    SetMinSize(FromDIP(wxSize(340, 320)));
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    Bind(wxEVT_PAINT, &BoardView::OnPaint, this);
    Bind(wxEVT_LEFT_DOWN, &BoardView::OnClick, this);
    Bind(wxEVT_SIZE, [this](wxSizeEvent &event) {
        Refresh();
        event.Skip();
    });
}

void BoardView::ShowPosition(const Board &position, std::optional<Coord> suggested_move, Symbol winner) {
    board = &position;
    hint = suggested_move;
    game_winner = winner;
    Refresh();
}

void BoardView::CenterOn(const Coord &coord) {
    center = coord;
    Refresh();
}

Coord BoardView::GetCenter() const {
    return center;
}

void BoardView::OnClick(wxMouseEvent &event) {
    const Grid grid(GetClientSize(), FromDIP(32));
    if (const auto coord = grid.GetCoord(event.GetPosition(), center))
        on_cell_click(*coord);
}

void BoardView::OnPaint(wxPaintEvent &) {
    wxAutoBufferedPaintDC dc(this);
    dc.SetBackground(wxBrush(wxColour(248, 250, 252)));
    dc.Clear();
    if (!board)
        return;

    const Grid grid(GetClientSize(), FromDIP(32));
    const wxPoint first = grid.FirstCell();
    const int step = grid.step;
    const int inset = step / 4;
    const auto last_move = board->GetLastMove();
    const wxPen cross_pen(wxColour(46, 85, 153), FromDIP(2));
    const wxPen circle_pen(wxColour(169, 71, 47), FromDIP(2));
    const wxBrush last_move_brush(wxColour(221, 231, 248));
    const wxBrush hint_brush(wxColour(203, 236, 218));
    const wxBrush outside_brush(wxColour(218, 223, 229));

    for (int y = first.y; y < grid.size.y; y += step) {
        for (int x = first.x; x < grid.size.x; x += step) {
            const auto coord = grid.GetCoord(wxPoint(x, y), center);
            dc.SetPen(*wxTRANSPARENT_PEN);
            if (!coord) {
                dc.SetBrush(outside_brush);
                dc.DrawRectangle(x, y, step, step);
                continue;
            }
            if (coord == hint || coord == last_move) {
                dc.SetBrush(coord == hint ? hint_brush : last_move_brush);
                dc.DrawRectangle(x, y, step, step);
            }
            const Symbol symbol = board->GetSymbol(*coord);
            if (symbol == Symbol::X) {
                dc.SetPen(cross_pen);
                dc.DrawLine(x + inset, y + inset, x + step - inset, y + step - inset);
                dc.DrawLine(x + step - inset, y + inset, x + inset, y + step - inset);
            } else if (symbol == Symbol::O) {
                dc.SetPen(circle_pen);
                dc.SetBrush(*wxTRANSPARENT_BRUSH);
                dc.DrawCircle(x + step / 2, y + step / 2, step / 4);
            }
        }
    }

    dc.SetPen(wxPen(wxColour(209, 217, 226)));
    for (int x = first.x; x < grid.size.x; x += step)
        dc.DrawLine(x, 0, x, grid.size.y);
    for (int y = first.y; y < grid.size.y; y += step)
        dc.DrawLine(0, y, grid.size.x, y);

    // тонкая рамка показывает клетку, чья координата указана как центр поля
    dc.SetPen(wxPen(wxColour(137, 151, 171)));
    dc.SetBrush(*wxTRANSPARENT_BRUSH);
    dc.DrawRectangle(grid.center_cell.x, grid.center_cell.y, step + 1, step + 1);

    if (game_winner != Symbol::None)
        DrawGameResult(dc, grid.size);
}

void BoardView::DrawGameResult(wxDC &dc, const wxSize &size) const {
    const bool player_won = game_winner == Symbol::X;
    const auto title = wxString::FromUTF8(player_won ? "поздравляем" : "ничего страшного ;^(");
    const auto subtitle = wxString::FromUTF8(player_won
        ? "вы доказали что вы не лох\nи обыграли алгоритм"
        : "в след раз обязательно получиться,\nне переживайте");

    const wxFont title_font(wxFontInfo(20).Family(wxFONTFAMILY_SWISS).Bold());
    const wxFont subtitle_font(wxFontInfo(12).Family(wxFONTFAMILY_SWISS));
    dc.SetFont(title_font);
    const auto title_size = dc.GetTextExtent(title);
    dc.SetFont(subtitle_font);
    const auto subtitle_size = dc.GetMultiLineTextExtent(subtitle);

    const int padding = FromDIP(20);
    const int gap = FromDIP(8);
    const int width = std::max(title_size.x, subtitle_size.x) + 2 * padding;
    const int height = title_size.y + gap + subtitle_size.y + 2 * padding;
    const wxRect card((size.x - width) / 2, (size.y - height) / 2, width, height);
    dc.SetPen(wxPen(wxColour(209, 217, 226)));
    dc.SetBrush(*wxWHITE_BRUSH);
    dc.DrawRoundedRectangle(card, FromDIP(12));

    dc.SetFont(title_font);
    dc.SetTextForeground(player_won ? wxColour(23, 100, 72) : wxColour(122, 64, 49));
    dc.DrawLabel(title, wxRect(card.x, card.y + padding, width, title_size.y), wxALIGN_CENTER);

    dc.SetFont(subtitle_font);
    dc.SetTextForeground(wxColour(52, 65, 85));
    const int subtitle_y = card.y + padding + title_size.y + gap;
    dc.DrawLabel(subtitle, wxRect(card.x, subtitle_y, width, subtitle_size.y), wxALIGN_CENTER);
}
