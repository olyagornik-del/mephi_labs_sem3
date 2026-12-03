#ifndef LABS_DICTIONARYCARD_H
#define LABS_DICTIONARYCARD_H

#include <wx/control.h> // wxControl::Ellipsize сокращает длинный текст
#include <wx/dc.h> // wxDC рисует карточку и текст

namespace DictionaryCard {
inline constexpr int width = 112;
inline constexpr int height = 56;

inline void Draw(wxDC &dc, const wxPoint &position, const wxFont &font, int key,
                 const wxString &value, bool highlighted) {
    wxColour fill = highlighted ? wxColour(219, 234, 254) : wxColour(255, 255, 255);
    wxColour border = highlighted ? wxColour(37, 99, 235) : wxColour(148, 163, 184);
    dc.SetBrush(wxBrush(fill));
    dc.SetPen(wxPen(border, highlighted ? 2 : 1));
    dc.DrawRoundedRectangle(position.x, position.y, width, height, 8);

    dc.SetFont(font.Bold());
    wxString key_text = wxString::Format("%d", key);
    dc.DrawText(key_text, position.x + (width - dc.GetTextExtent(key_text).GetWidth()) / 2,
                position.y + 7);
    dc.SetFont(font);
    // длинное значение сокращается только на рисунке, поиск покажет его целиком
    wxString value_text = wxControl::Ellipsize(value, dc, wxELLIPSIZE_END, width - 12);
    dc.DrawText(value_text, position.x + (width - dc.GetTextExtent(value_text).GetWidth()) / 2,
                position.y + 31);
}
}

#endif //LABS_DICTIONARYCARD_H
