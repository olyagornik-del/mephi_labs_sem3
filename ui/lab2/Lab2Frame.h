#ifndef LABS_LAB2FRAME_H
#define LABS_LAB2FRAME_H

#include <future> // результат фонового поиска, который забирает окно
#include <memory> // окно владеет доской через std::unique_ptr
#include <optional> // результат может быть только у одного алгоритма
#include <wx/frame.h> // отдельное окно игры в крестики-нолики
#include <wx/timer.h> // проверяет готовность поиска в потоке окна
#include "../../game/Positions.h" // доска и последовательности ходов
#include "../../metrics/SearchMetrics.h" // результаты поиска с длительностью

class BoardView;
class wxButton;
class wxCheckBox;
class wxChoice;
class wxPanel;
class wxSizer;
class wxStaticText;
class wxTextCtrl;

class Lab2Frame : public wxFrame {
private:
    enum class SearchAction { Play, Hint, Compare };

    struct SearchResults {
        std::optional<MeasuredSearch> minimax;
        std::optional<MeasuredSearch> alpha_beta;
    };

    std::unique_ptr<Board> board;
    bool use_hash{};
    std::optional<Coord> hint;
    std::optional<Coord> minimax_move;
    std::optional<Coord> alpha_beta_move;
    SearchAction search_action{SearchAction::Hint};
    std::future<SearchResults> pending_search;
    wxTimer search_timer;

    BoardView *board_view;
    wxPanel *controls;
    wxChoice *algorithm_choice;
    wxChoice *storage_choice;
    wxChoice *depth_choice;
    wxCheckBox *analysis_mode;
    wxButton *hint_button;
    wxButton *compare_button;
    wxButton *minimax_show_button;
    wxButton *alpha_beta_show_button;
    wxStaticText *turn_text;
    wxStaticText *center_text;
    wxTextCtrl *minimax_text;
    wxTextCtrl *alpha_beta_text;

    wxSizer *CreateCameraControls(wxWindow *parent);
    wxPanel *CreateSearchControls(wxWindow *parent);
    Symbol GetTurn() const;
    void CenterField(const Coord &coord);
    void UpdatePosition();
    void ClearResults();
    void SetPosition(std::unique_ptr<Board> position, bool analyze);
    void OnCellClick(const Coord &coord);
    void OnStorageChanged(wxCommandEvent &event);
    void OnChooseSample(wxCommandEvent &event);
    void OnEnterPosition(wxCommandEvent &event);
    void StartAutomaticReply();
    void StartSearch(SearchAction action);
    void OnSearchReady(wxTimerEvent &event);
    void OnClose(wxCloseEvent &event);

public:
    // открывает игру с пустой доской, где человек играет за X
    Lab2Frame();
};

#endif //LABS_LAB2FRAME_H
