#ifndef LABS_LAB1FRAME_H
#define LABS_LAB1FRAME_H

#include <optional> // при удалении и переключении подсвечивать нечего
#include <string> // значения хранятся как std::string
#include <wx/frame.h> // wxFrame — главное окно
#include <wx/weakref.h> // ссылка на окно игры очищается, когда окно закрыто
#include "../../atd/HashDictionary.h" // словарь с корзинами
#include "../../atd/TreeDictionary.h" // словарь на AVL-дереве

class wxChoice;
class wxSimplebook;
class wxStaticText;
class wxTextCtrl;
class TreeView;
class HashView;

class Lab1Frame : public wxFrame {
private:
    using Dictionary = IDictionary<int, std::string>;

    // оба словаря живут в окне, поэтому выбор хранилища сохраняет их записи
    TreeDictionary<int, std::string> tree_dictionary;
    HashDictionary<int, std::string> hash_dictionary;

    // поля и подписи принадлежат панели wxWidgets
    wxChoice *storage_choice;
    wxTextCtrl *key_input;
    wxTextCtrl *value_input;
    wxTextCtrl *result_output;
    wxStaticText *dictionary_info;
    TreeView *tree_view;
    HashView *hash_view;
    wxSimplebook *views;
    wxWeakRef<wxFrame> tic_tac_toe_frame;

    Dictionary& GetActiveDictionary();
    int ReadKey() const;
    void UpdateDictionaryInfo();
    void UpdateDictionaryView(std::optional<int> selected_key = std::nullopt);
    // открывает крестики-нолики или возвращает уже открытое окно на передний план
    void OpenTicTacToe(wxCommandEvent &event);
    void OnStorageChanged(wxCommandEvent &event);
    void OnAdd(wxCommandEvent &event);
    void OnFind(wxCommandEvent &event);
    void OnRemove(wxCommandEvent &event);

public:
    Lab1Frame();
};

#endif //LABS_LAB1FRAME_H
