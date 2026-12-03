#ifndef LABS_HASHVIEW_H
#define LABS_HASHVIEW_H

#include <optional> // ключ подсвеченной записи может отсутствовать
#include <string> // std::string для значений словаря
#include <vector> // строки корзин и карточки для отрисовки
#include <wx/scrolwin.h> // область схемы с прокруткой
#include "../../atd/HashDictionary.h" // обход записей в корзинах

class HashView : public wxScrolledWindow {
private:
    struct Card {
        int key;
        wxString value;
    };

    std::vector<std::vector<Card>> rows;
    std::optional<int> highlighted_key;

    void OnPaint(wxPaintEvent &event);

public:
    explicit HashView(wxWindow *parent);
    void ShowTable(const HashDictionary<int, std::string> &dictionary,
                   std::optional<int> selected_key = std::nullopt);
};

#endif //LABS_HASHVIEW_H
