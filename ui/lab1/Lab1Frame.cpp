#include "Lab1Frame.h" // объявление главного окна
#include "HashView.h" // схема корзин и цепочек
#include "TreeView.h" // схема узлов AVL-дерева
#include "../lab2/Lab2Frame.h" // отдельное окно игры крестики-нолики

#include <limits> // границы целочисленного ключа
#include <wx/button.h> // кнопки операций
#include <wx/choice.h> // выбор хранилища
#include <wx/menu.h> // пункт для перехода к ЛР-2
#include <wx/panel.h> // панель, которая владеет элементами окна
#include <wx/simplebook.h> // переключает схемы в одной области
#include <wx/sizer.h> // размещает элементы в окне
#include <wx/stattext.h> // подписи и счётчик записей
#include <wx/textctrl.h> // поля ввода и вывода
#include "../../my_except.h" // ошибки ввода и операций словаря

Lab1Frame::Lab1Frame():
    wxFrame(nullptr, wxID_ANY, wxString::FromUTF8("ЛР-1 — Словари")) {
    auto *menu = new wxMenu();
    auto *tic_tac_toe_item = menu->Append(wxID_ANY, wxString::FromUTF8("Крестики-нолики (ЛР-2)"));
    auto *menu_bar = new wxMenuBar();
    menu_bar->Append(menu, wxString::FromUTF8("ЛР-2"));
    SetMenuBar(menu_bar);
    Bind(wxEVT_MENU, &Lab1Frame::OpenTicTacToe, this, tic_tac_toe_item->GetId());

    auto *panel = new wxPanel(this);
    auto *content = new wxBoxSizer(wxHORIZONTAL);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    auto *tic_tac_toe_button = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Открыть ЛР-2 — Крестики-нолики"));
    layout->Add(tic_tac_toe_button, 0, wxLEFT | wxRIGHT | wxTOP, 16);
    tic_tac_toe_button->Bind(wxEVT_BUTTON, &Lab1Frame::OpenTicTacToe, this);

    auto *fields = new wxFlexGridSizer(2, 8, 12);
    fields->AddGrowableCol(1); // при расширении окна растут поля, подписи остаются слева

    storage_choice = new wxChoice(panel, wxID_ANY);
    storage_choice->Append(wxString::FromUTF8("AVL-дерево"));
    storage_choice->Append(wxString::FromUTF8("Хеш-таблица"));
    storage_choice->SetSelection(0);
    key_input = new wxTextCtrl(panel, wxID_ANY);
    value_input = new wxTextCtrl(panel, wxID_ANY);

    fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Хранилище")),
                0, wxALIGN_CENTER_VERTICAL);
    fields->Add(storage_choice, 1, wxEXPAND);
    fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Ключ (целое число)")),
                0, wxALIGN_CENTER_VERTICAL);
    fields->Add(key_input, 1, wxEXPAND);
    fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8("Значение")),
                0, wxALIGN_CENTER_VERTICAL);
    fields->Add(value_input, 1, wxEXPAND);
    layout->Add(fields, 0, wxEXPAND | wxALL, 16);

    auto *buttons = new wxBoxSizer(wxHORIZONTAL);
    auto *add_button = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Добавить"));
    auto *find_button = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Найти"));
    auto *remove_button = new wxButton(panel, wxID_ANY, wxString::FromUTF8("Удалить"));
    buttons->Add(add_button, 0, wxRIGHT, 8);
    buttons->Add(find_button, 0, wxRIGHT, 8);
    buttons->Add(remove_button);
    layout->Add(buttons, 0, wxLEFT | wxRIGHT | wxBOTTOM, 16);

    dictionary_info = new wxStaticText(panel, wxID_ANY, wxEmptyString);
    layout->Add(dictionary_info, 0, wxLEFT | wxRIGHT | wxBOTTOM, 16);
    result_output = new wxTextCtrl(panel, wxID_ANY,
                                   wxString::FromUTF8("Введите ключ и выберите действие."),
                                   wxDefaultPosition, wxSize(380, 72),
                                   wxTE_MULTILINE | wxTE_READONLY);
    layout->Add(result_output, 1, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 16);

    // привязка вызывает нужный метод окна, когда пользователь выбирает действие
    storage_choice->Bind(wxEVT_CHOICE, &Lab1Frame::OnStorageChanged, this);
    add_button->Bind(wxEVT_BUTTON, &Lab1Frame::OnAdd, this);
    find_button->Bind(wxEVT_BUTTON, &Lab1Frame::OnFind, this);
    remove_button->Bind(wxEVT_BUTTON, &Lab1Frame::OnRemove, this);

    // выбор хранилища управляет страницей схемы, отдельные вкладки здесь не нужны
    views = new wxSimplebook(panel);
    tree_view = new TreeView(views);
    hash_view = new HashView(views);
    views->AddPage(tree_view, wxEmptyString, true);
    views->AddPage(hash_view, wxEmptyString);
    content->Add(layout, 0, wxEXPAND);
    content->Add(views, 1, wxEXPAND | wxTOP | wxRIGHT | wxBOTTOM, 16);
    UpdateDictionaryInfo();
    UpdateDictionaryView();
    panel->SetSizer(content);
    auto *frame_layout = new wxBoxSizer(wxVERTICAL);
    frame_layout->Add(panel, 1, wxEXPAND);
    SetSizerAndFit(frame_layout);
    Centre();
    key_input->SetFocus();
}

void Lab1Frame::OpenTicTacToe(wxCommandEvent &) {
    if (!tic_tac_toe_frame)
        tic_tac_toe_frame = new Lab2Frame();
    tic_tac_toe_frame->Show();
    tic_tac_toe_frame->Restore();
    tic_tac_toe_frame->Raise();
}

Lab1Frame::Dictionary& Lab1Frame::GetActiveDictionary() {
    // кнопки работают через общий интерфейс независимо от выбора хранилища
    if (storage_choice->GetSelection() == 0)
        return tree_dictionary;
    return hash_dictionary;
}

int Lab1Frame::ReadKey() const {
    wxString text = key_input->GetValue();
    text.Trim().Trim(false);
    long key;
    // на macOS long шире int, поэтому после разбора проверяем границы ключа
    if (!text.ToLong(&key) || key < std::numeric_limits<int>::min() ||
        key > std::numeric_limits<int>::max())
        throw InvalidArgument("ключ должен быть целым числом в диапазоне int");
    return static_cast<int>(key);
}

void Lab1Frame::UpdateDictionaryInfo() {
    const Dictionary &dictionary = GetActiveDictionary();
    dictionary_info->SetLabel(wxString::Format(
        wxString::FromUTF8("Записей: %d    Вместимость: %d"),
        dictionary.GetCount(), dictionary.GetCapacity()));
}

void Lab1Frame::UpdateDictionaryView(std::optional<int> selected_key) {
    // для схемы нужны связи дерева или корзины, поэтому передаём конкретный словарь
    if (storage_choice->GetSelection() == 0) {
        views->SetSelection(0);
        tree_view->ShowTree(tree_dictionary, selected_key);
    } else {
        views->SetSelection(1);
        hash_view->ShowTable(hash_dictionary, selected_key);
    }
}

void Lab1Frame::OnStorageChanged(wxCommandEvent &) {
    UpdateDictionaryInfo();
    UpdateDictionaryView();
    result_output->ChangeValue(wxString::FromUTF8("Выбрано хранилище: ") +
                               storage_choice->GetStringSelection());
}

void Lab1Frame::OnAdd(wxCommandEvent &) {
    try {
        int key = ReadKey();
        // в словаре обычная строка C++, преобразуем текст окна в UTF-8
        GetActiveDictionary().Add(key, value_input->GetValue().ToStdString(wxConvUTF8));
        UpdateDictionaryInfo();
        UpdateDictionaryView(key);
        result_output->ChangeValue(wxString::FromUTF8("Запись добавлена."));
    } catch (const AlreadyExists &) {
        // обе реализации словаря проверяют повтор по ключу
        result_output->ChangeValue(wxString::FromUTF8("Такой ключ уже есть в словаре."));
    } catch (const ParentForErrors &error) {
        result_output->ChangeValue(wxString::FromUTF8(error.what()));
    }
}

void Lab1Frame::OnFind(wxCommandEvent &) {
    try {
        int key = ReadKey();
        std::string value = GetActiveDictionary().Get(key);
        UpdateDictionaryView(key);
        result_output->ChangeValue(wxString::FromUTF8("Найденное значение: ") +
                                   wxString::FromUTF8(value));
    } catch (const ParentForErrors &error) {
        result_output->ChangeValue(wxString::FromUTF8(error.what()));
    }
}

void Lab1Frame::OnRemove(wxCommandEvent &) {
    try {
        GetActiveDictionary().Remove(ReadKey());
        UpdateDictionaryInfo();
        UpdateDictionaryView();
        result_output->ChangeValue(wxString::FromUTF8("Запись удалена."));
    } catch (const ParentForErrors &error) {
        result_output->ChangeValue(wxString::FromUTF8(error.what()));
    }
}
