#include "Lab2Frame.h" // объявление окна и состояния поиска
#include "BoardView.h" // поле для показа позиции и кликов

#include <cctype> // проверяет пробел между двумя координатами
#include <chrono> // проверка готовности фоновой задачи без ожидания
#include <cstddef> // размер списка при создании std::span
#include <exception> // перехват ошибок ввода, доски и фонового поиска
#include <limits> // проверяет предел размера массива ходов
#include <sstream> // чтение координат из строк
#include <span> // передаёт разобранные координаты загрузчику позиции
#include <string> // строки ручного ввода
#include <utility> // передаёт владение доской и рабочей копией
#include <wx/arrstr.h> // список названий готовых позиций
#include <wx/button.h> // кнопки игры и перемещения поля
#include <wx/checkbox.h> // переключатель режима анализа
#include <wx/choice.h> // выбор словаря, алгоритма и глубины
#include <wx/choicdlg.h> // диалог выбора готовой позиции
#include <wx/sizer.h> // размещение поля, настроек и результатов
#include <wx/statbox.h> // рамки вокруг результатов двух алгоритмов
#include <wx/stattext.h> // подписи и текущий ход
#include <wx/textctrl.h> // вывод результатов двух алгоритмов
#include <wx/textdlg.h> // многострочный ввод ходов
#include "../../agents/AlphaBetaAgent.h" // поиск с отсечениями
#include "../../agents/MinimaxAgent.h" // поиск без отсечений
#include "../../atd/HashDictionary.h" // хранилище клеток на хеш-таблице
#include "../../atd/TreeDictionary.h" // хранилище клеток на AVL-дереве
#include "../../core/DynamicArray.h" // накопление ходов при ручном вводе
#include "../../examples/SamplePositions.h" // готовые примеры позиций
#include "../../game/Positions.h" // восстановление доски по истории
#include "../../game/Rules.h" // определение победителя
#include "../../my_except.h" // ошибки ручного ввода

namespace {
std::unique_ptr<IDictionary<Coord, Symbol>> MakeStorage(bool use_hash) {
    if (use_hash)
        return std::make_unique<HashDictionary<Coord, Symbol, CoordHash>>();
    return std::make_unique<TreeDictionary<Coord, Symbol>>();
}

std::unique_ptr<Board> ReplayBoard(const Board &source, bool use_hash) {
    auto copy = std::make_unique<Board>(MakeStorage(use_hash));
    for (int i = 0; i < source.GetCount(); ++i) {
        const Coord coord = source.GetMoveCoord(i);
        copy->Place(coord, source.GetSymbol(coord));
    }
    return copy;
}

wxString FormatCoord(const Coord &coord) {
    return wxString::Format("(%lld, %lld)", static_cast<long long>(coord.x),
                            static_cast<long long>(coord.y));
}

wxString FormatResult(const MeasuredSearch &search) {
    const wxString move = search.result.move ? FormatCoord(*search.result.move) :
                                              wxString::FromUTF8("Нет хода");
    return move + wxString::Format(wxString::FromUTF8(
        "\nВремя  %.3f мс\nУзлы  %llu\nОценка  %lld"),
        search.milliseconds, static_cast<unsigned long long>(search.result.visited_nodes),
        static_cast<long long>(search.result.score));
}
}

Lab2Frame::Lab2Frame():
    wxFrame(nullptr, wxID_ANY, wxString::FromUTF8("ЛР-2 — Крестики-нолики")),
    board(std::make_unique<Board>(MakeStorage(false))), search_timer(this) {
    auto *panel = new wxPanel(this);
    auto *layout = new wxBoxSizer(wxHORIZONTAL);
    auto *field = new wxBoxSizer(wxVERTICAL);
    turn_text = new wxStaticText(panel, wxID_ANY, wxEmptyString);
    field->Add(turn_text, 0, wxBOTTOM, FromDIP(8));
    board_view = new BoardView(panel, [this](const Coord &coord) { OnCellClick(coord); });
    field->Add(board_view, 1, wxEXPAND | wxBOTTOM, FromDIP(8));
    field->Add(CreateCameraControls(panel), 0, wxEXPAND);
    layout->Add(field, 1, wxEXPAND | wxRIGHT, FromDIP(16));

    auto *sidebar = new wxBoxSizer(wxVERTICAL);
    controls = CreateSearchControls(panel);
    sidebar->Add(controls, 0, wxEXPAND | wxBOTTOM, FromDIP(14));

    auto *results = new wxBoxSizer(wxHORIZONTAL);
    const auto add_result = [this, panel, results](const char *name, wxButton *&show_button) {
        auto *column = new wxStaticBoxSizer(wxVERTICAL, panel, wxString::FromUTF8(name));
        auto *output = new wxTextCtrl(column->GetStaticBox(), wxID_ANY, wxEmptyString,
                                      wxDefaultPosition, FromDIP(wxSize(142, 92)),
                                      wxTE_READONLY | wxTE_MULTILINE | wxTE_DONTWRAP);
        column->Add(output, 1, wxEXPAND | wxALL, FromDIP(4));
        show_button = new wxButton(column->GetStaticBox(), wxID_ANY, wxString::FromUTF8("Показать ход"));
        column->Add(show_button, 0, wxEXPAND | wxALL, FromDIP(4));
        results->Add(column, 1, wxEXPAND | wxRIGHT, FromDIP(4));
        return output;
    };
    minimax_text = add_result("Минимакс (М)", minimax_show_button);
    alpha_beta_text = add_result("Альфа-бета (А)", alpha_beta_show_button);
    minimax_show_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        if (minimax_move)
            CenterField(*minimax_move);
    });
    alpha_beta_show_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        if (alpha_beta_move)
            CenterField(*alpha_beta_move);
    });
    sidebar->Add(results, 0, wxEXPAND);
    layout->Add(sidebar, 0, wxEXPAND);
    auto *page = new wxBoxSizer(wxVERTICAL);
    page->Add(layout, 1, wxEXPAND | wxALL, FromDIP(16));
    panel->SetSizer(page);
    auto *frame_layout = new wxBoxSizer(wxVERTICAL);
    frame_layout->Add(panel, 1, wxEXPAND);
    CreateStatusBar();
    SetSizerAndFit(frame_layout);
    SetClientSize(FromDIP(wxSize(940, 620)));
    Centre();

    Bind(wxEVT_TIMER, &Lab2Frame::OnSearchReady, this, search_timer.GetId());
    Bind(wxEVT_CLOSE_WINDOW, &Lab2Frame::OnClose, this);
    CenterField(Coord{});
    UpdatePosition();
}

wxSizer *Lab2Frame::CreateCameraControls(wxWindow *parent) {
    auto *camera = new wxBoxSizer(wxHORIZONTAL);
    const auto add_arrow = [this, parent, camera](const char *label, int dx, int dy) {
        auto *button = new wxButton(parent, wxID_ANY, wxString::FromUTF8(label),
                                    wxDefaultPosition, FromDIP(wxSize(32, -1)), wxBU_EXACTFIT);
        camera->Add(button, 0, wxRIGHT, FromDIP(4));
        button->Bind(wxEVT_BUTTON, [this, dx, dy](wxCommandEvent &) {
            if (const auto next = board_view->GetCenter().Offset(dx, dy))
                CenterField(*next);
        });
    };
    add_arrow("←", -1, 0);
    add_arrow("↑", 0, -1);
    add_arrow("↓", 0, 1);
    add_arrow("→", 1, 0);
    auto *last_button = new wxButton(parent, wxID_ANY, wxString::FromUTF8("К последнему ходу"));
    last_button->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
        CenterField(board->GetLastMove().value_or(Coord{}));
    });
    camera->Add(last_button, 0, wxRIGHT, FromDIP(8));
    center_text = new wxStaticText(parent, wxID_ANY, wxEmptyString, wxDefaultPosition,
                                   wxDefaultSize, wxST_NO_AUTORESIZE);
    camera->Add(center_text, 1, wxALIGN_CENTER_VERTICAL);
    return camera;
}

wxPanel *Lab2Frame::CreateSearchControls(wxWindow *parent) {
    auto *panel = new wxPanel(parent);
    auto *layout = new wxBoxSizer(wxVERTICAL);
    auto *fields = new wxFlexGridSizer(2, FromDIP(6), FromDIP(10));
    fields->AddGrowableCol(1);
    const auto add_choice = [panel, fields](const char *label) {
        fields->Add(new wxStaticText(panel, wxID_ANY, wxString::FromUTF8(label)),
                    0, wxALIGN_CENTER_VERTICAL);
        auto *choice = new wxChoice(panel, wxID_ANY);
        fields->Add(choice, 0, wxEXPAND);
        return choice;
    };
    storage_choice = add_choice("Хранилище");
    storage_choice->Append(wxString::FromUTF8("AVL-дерево"));
    storage_choice->Append(wxString::FromUTF8("Хеш-таблица"));
    storage_choice->SetSelection(0);
    algorithm_choice = add_choice("Алгоритм");
    algorithm_choice->Append(wxString::FromUTF8("Альфа-бета"));
    algorithm_choice->Append(wxString::FromUTF8("Минимакс"));
    algorithm_choice->SetSelection(0);
    depth_choice = add_choice("Глубина поиска");
    for (int depth = 1; depth <= 3; ++depth)
        depth_choice->Append(wxString::Format("%d", depth));
    depth_choice->SetSelection(1);
    layout->Add(fields, 0, wxEXPAND | wxBOTTOM, FromDIP(10));

    analysis_mode = new wxCheckBox(panel, wxID_ANY, wxString::FromUTF8("Режим анализа"));
    analysis_mode->SetToolTip(wxString::FromUTF8("В анализе X и O ставятся вручную."));
    layout->Add(analysis_mode, 0, wxBOTTOM, FromDIP(10));
    const auto add_button = [this, panel, layout](const char *label, auto handler) {
        auto *button = new wxButton(panel, wxID_ANY, wxString::FromUTF8(label));
        button->Bind(wxEVT_BUTTON, handler);
        layout->Add(button, 0, wxEXPAND | wxBOTTOM, FromDIP(4));
        return button;
    };
    add_button("Новая партия", [this](wxCommandEvent &) {
        try {
            SetPosition(std::make_unique<Board>(MakeStorage(use_hash)), false);
        } catch (const std::exception &error) {
            SetStatusText(wxString::FromUTF8(error.what()));
        }
    });
    add_button("Загрузить пример", [this](wxCommandEvent &event) { OnChooseSample(event); });
    add_button("Ввести ходы", [this](wxCommandEvent &event) { OnEnterPosition(event); });
    hint_button = add_button("Подсказать ход O", [this](wxCommandEvent &) {
        StartSearch(SearchAction::Hint);
    });
    compare_button = add_button("Сравнить алгоритмы", [this](wxCommandEvent &) {
        StartSearch(SearchAction::Compare);
    });
    storage_choice->Bind(wxEVT_CHOICE, &Lab2Frame::OnStorageChanged, this);
    for (wxChoice *choice : {algorithm_choice, depth_choice}) {
        choice->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) {
            ClearResults();
            UpdatePosition();
            StartAutomaticReply();
        });
    }
    analysis_mode->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent &) {
        ClearResults();
        UpdatePosition();
        StartAutomaticReply();
    });
    panel->SetSizer(layout);
    return panel;
}

Symbol Lab2Frame::GetTurn() const {
    if (board->GetCount() % 2 == 0)
        return Symbol::X;
    return Symbol::O;
}

void Lab2Frame::CenterField(const Coord &coord) {
    board_view->CenterOn(coord);
    const wxString label = wxString::FromUTF8("Центр ") + FormatCoord(coord);
    center_text->SetLabel(label);
    center_text->SetToolTip(label);
}

void Lab2Frame::UpdatePosition() {
    const bool searching = pending_search.valid();
    const Symbol winner = GetWinner(*board);
    const Symbol turn = GetTurn();
    controls->Enable(!searching);
    hint_button->Enable(!searching && winner == Symbol::None && turn == Symbol::O);
    compare_button->Enable(!searching && winner == Symbol::None);
    minimax_show_button->Enable(minimax_move.has_value());
    alpha_beta_show_button->Enable(alpha_beta_move.has_value());
    if (winner == Symbol::X)
        turn_text->SetLabel(wxString::FromUTF8("Победили крестики (X)"));
    else if (winner == Symbol::O)
        turn_text->SetLabel(wxString::FromUTF8("Победили нолики (O)"));
    else if (analysis_mode->GetValue())
        turn_text->SetLabel(wxString::FromUTF8(turn == Symbol::X
            ? "Анализ · следующий ход X" : "Анализ · следующий ход O"));
    else
        turn_text->SetLabel(wxString::FromUTF8(turn == Symbol::X
            ? "Ваш ход — крестик (X)" : "Ход компьютера — нолик (O)"));
    board_view->ShowPosition(*board, hint, minimax_move, alpha_beta_move,
                             analysis_mode->GetValue() ? Symbol::None : winner);
}

void Lab2Frame::ClearResults() {
    hint.reset();
    minimax_move.reset();
    alpha_beta_move.reset();
    minimax_text->ChangeValue(wxEmptyString);
    alpha_beta_text->ChangeValue(wxEmptyString);
    SetStatusText(wxEmptyString);
}

void Lab2Frame::SetPosition(std::unique_ptr<Board> position, bool analyze) {
    board = std::move(position);
    analysis_mode->SetValue(analyze);
    ClearResults();
    CenterField(board->GetLastMove().value_or(Coord{}));
    UpdatePosition();
}

void Lab2Frame::OnCellClick(const Coord &coord) {
    if (pending_search.valid() || GetWinner(*board) != Symbol::None)
        return;
    const Symbol turn = GetTurn();
    if (turn == Symbol::O && !analysis_mode->GetValue()) {
        StartAutomaticReply();
        return;
    }
    if (!board->IsEmpty(coord)) {
        SetStatusText(wxString::FromUTF8("Эта клетка уже занята."));
        return;
    }
    try {
        board->Place(coord, turn);
        ClearResults();
        UpdatePosition();
        StartAutomaticReply();
    } catch (const std::exception &error) {
        UpdatePosition();
        SetStatusText(wxString::FromUTF8(error.what()));
    }
}

void Lab2Frame::OnStorageChanged(wxCommandEvent &) {
    const bool selected_hash = storage_choice->GetSelection() == 1;
    try {
        board = ReplayBoard(*board, selected_hash);
        use_hash = selected_hash;
        ClearResults();
        UpdatePosition();
        StartAutomaticReply();
    } catch (const std::exception &error) {
        storage_choice->SetSelection(use_hash ? 1 : 0);
        SetStatusText(wxString::FromUTF8(error.what()));
    }
}

void Lab2Frame::OnChooseSample(wxCommandEvent &) {
    const auto samples = GetSamplePositions();
    wxArrayString choices;
    for (const Position &sample : samples)
        choices.Add(wxString::FromUTF8(sample.id.data(), sample.id.size()));

    wxSingleChoiceDialog dialog(this, wxString::FromUTF8("В этих позициях уже сыграны ходы. Выберите пример для продолжения игры с компьютером."),
                                wxString::FromUTF8("Примеры позиций"), choices);
    if (dialog.ShowModal() != wxID_OK)
        return;
    try {
        SetPosition(CreatePositionBoard(samples[dialog.GetSelection()], MakeStorage(use_hash)), false);
        StartAutomaticReply();
    } catch (const std::exception &error) {
        SetStatusText(wxString::FromUTF8(error.what()));
    }
}

void Lab2Frame::OnEnterPosition(wxCommandEvent &) {
    wxTextEntryDialog dialog(this, wxString::FromUTF8(
        "Одна строка на ход. Введите x и y через пробел.\nПервый ход X, дальше X и O чередуются."),
        wxString::FromUTF8("Ввод позиции"), wxEmptyString, wxOK | wxCANCEL | wxTE_MULTILINE);
    if (dialog.ShowModal() != wxID_OK)
        return;

    try {
        DynamicArray<Coord> moves;
        std::istringstream input(dialog.GetValue().ToStdString());
        std::string line;
        while (std::getline(input, line)) {
            std::istringstream row(line);
            row >> std::ws;
            if (row.eof())
                continue;
            Coord coord;
            if (!(row >> coord.x) || !std::isspace(row.peek()) ||
                !(row >> coord.y) || !(row >> std::ws).eof())
                throw InvalidArgument("для каждого хода укажите два целых числа из диапазона int64_t");
            if (moves.GetSize() == std::numeric_limits<int>::max())
                throw OutOfRange("достигнут предел числа ходов");
            const int index = moves.GetSize();
            moves.Resize(index + 1);
            moves.Set(index, coord);
        }
        if (moves.GetSize() == 0)
            throw InvalidArgument("введите хотя бы один ход");
        const Position position{"manual", std::span(&moves.GetRef(0), static_cast<std::size_t>(moves.GetSize()))};
        SetPosition(CreatePositionBoard(position, MakeStorage(use_hash)), true);
    } catch (const AlreadyExists &) {
        SetStatusText(wxString::FromUTF8("В списке ходов повторяется клетка."));
    } catch (const std::exception &error) {
        SetStatusText(wxString::FromUTF8(error.what()));
    }
}

void Lab2Frame::StartAutomaticReply() {
    if (!analysis_mode->GetValue() && GetTurn() == Symbol::O)
        StartSearch(SearchAction::Play);
}

void Lab2Frame::StartSearch(SearchAction action) {
    if (pending_search.valid() || GetWinner(*board) != Symbol::None)
        return;

    const Symbol player = GetTurn();
    if (action != SearchAction::Compare && player != Symbol::O)
        return;
    const int depth = depth_choice->GetSelection() + 1;
    const bool minimax_selected = algorithm_choice->GetSelection() == 1;
    ClearResults();
    try {
        auto working_board = ReplayBoard(*board, use_hash);
        if (!search_timer.Start(30))
            throw InvalidArgument("не удалось запустить проверку результата поиска");
        search_action = action;
        pending_search = std::async(std::launch::async,
            [working = std::move(working_board), action, player, depth, minimax_selected,
             use_hash = use_hash]() {
                SearchResults results;
                if (action == SearchAction::Compare) {
                    // у каждого алгоритма свежее хранилище с той же историей ходов
                    auto second_board = ReplayBoard(*working, use_hash);
                    results.minimax = MeasureSearch(MinimaxAgent(player, depth), *working);
                    results.alpha_beta = MeasureSearch(AlphaBetaAgent(player, depth), *second_board);
                } else if (minimax_selected) {
                    results.minimax = MeasureSearch(MinimaxAgent(player, depth), *working);
                } else {
                    results.alpha_beta = MeasureSearch(AlphaBetaAgent(player, depth), *working);
                }
                return results;
            });
        SetStatusText(wxString::FromUTF8(action == SearchAction::Compare
            ? "Идёт сравнение алгоритмов…" : "Идёт поиск хода…"));
    } catch (const std::exception &error) {
        search_timer.Stop();
        SetStatusText(wxString::FromUTF8(error.what()));
    }
    UpdatePosition();
}

void Lab2Frame::OnSearchReady(wxTimerEvent &) {
    if (!pending_search.valid() ||
        pending_search.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready)
        return;

    search_timer.Stop();
    SetStatusText(wxEmptyString);
    try {
        // get() переносит в поток окна результат или ошибку рабочего потока
        const SearchResults results = pending_search.get();
        if (results.minimax)
            minimax_text->ChangeValue(FormatResult(*results.minimax));
        if (results.alpha_beta)
            alpha_beta_text->ChangeValue(FormatResult(*results.alpha_beta));
        if (search_action == SearchAction::Compare) {
            if (results.minimax)
                minimax_move = results.minimax->result.move;
            if (results.alpha_beta)
                alpha_beta_move = results.alpha_beta->result.move;
            SetStatusText(wxString::FromUTF8("Сравнение завершено. М — Минимакс, А — альфа-бета."));
        } else {
            const auto &search = results.minimax ? *results.minimax : *results.alpha_beta;
            if (!search.result.move) {
                SetStatusText(wxString::FromUTF8("Поиск не нашёл доступного хода."));
            } else if (search_action == SearchAction::Play) {
                board->Place(*search.result.move, Symbol::O);
            } else {
                hint = search.result.move;
            }
        }
    } catch (const std::exception &error) {
        SetStatusText(wxString::FromUTF8(error.what()));
    }
    UpdatePosition();
}

void Lab2Frame::OnClose(wxCloseEvent &event) {
    if (pending_search.valid() && event.CanVeto()) {
        event.Veto();
        SetStatusText(wxString::FromUTF8("Дождитесь окончания поиска, чтобы закрыть окно."));
        return;
    }
    event.Skip();
}
