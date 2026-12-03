#ifndef LABS_TREEVIEW_H
#define LABS_TREEVIEW_H

#include <optional> // родитель и подсвеченный ключ могут отсутствовать
#include <string> // тип значения в словаре
#include <vector> // карточки для отрисовки
#include <wx/scrolwin.h> // область схемы с прокруткой
#include "../../atd/TreeDictionary.h" // обход узлов AVL-словаря

class TreeView : public wxScrolledWindow {
private:
    struct Card {
        int key;
        wxString value;
        std::optional<int> parent_key;
        int depth;
    };

    std::vector<Card> cards;
    std::optional<int> highlighted_key;

    wxPoint GetCardPosition(int index, int depth) const;
    void OnPaint(wxPaintEvent &event);

public:
    explicit TreeView(wxWindow *parent);
    void ShowTree(const TreeDictionary<int, std::string> &dictionary,
                  std::optional<int> selected_key = std::nullopt);
};

#endif //LABS_TREEVIEW_H
