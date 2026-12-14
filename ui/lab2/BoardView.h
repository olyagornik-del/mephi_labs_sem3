#ifndef LABS_BOARDVIEW_H
#define LABS_BOARDVIEW_H

#include <functional> // передаёт координату клика окну игры
#include <optional> // клетка рекомендации появляется после поиска
#include <wx/panel.h> // панель для отрисовки и обработки мыши
#include "../../game/Board.h" // читает клетки и последний ход

class BoardView : public wxPanel {
private:
    const Board *board{};
    Coord center{};
    std::optional<Coord> hint;
    std::function<void(const Coord &)> on_cell_click;

    void OnPaint(wxPaintEvent &event);
    void OnClick(wxMouseEvent &event);

public:
    // создаёт поле и передаёт координату нажатой клетки обработчику
    BoardView(wxWindow *parent, std::function<void(const Coord &)> on_cell_click);

    // показывает текущую доску и при наличии подсвечивает рекомендованный ход
    void ShowPosition(const Board &position, std::optional<Coord> suggested_move);

    // перемещает видимый участок к указанной клетке
    void CenterOn(const Coord &coord);

    // возвращает координату в центре видимого участка
    Coord GetCenter() const;
};

#endif //LABS_BOARDVIEW_H
