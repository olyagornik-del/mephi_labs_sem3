#include <wx/app.h> // запуск приложения и обработка событий
#include "Lab1Frame.h" // главное окно ЛР-1

class Lab1App : public wxApp {
public:
    bool OnInit() override {
        auto *frame = new Lab1Frame();
        frame->Show();
        return true;
    }
};

// wxWidgets создаёт точку входа и запускает обработку событий окна
wxIMPLEMENT_APP(Lab1App);
