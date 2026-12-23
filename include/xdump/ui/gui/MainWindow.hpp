/**************************************************************\

 ██╗  ██╗ █████╗ ██████╗ ████████╗ █████╗ ███╗   ██╗██╗ █████╗
 ╚██╗██╔╝██╔══██╗██╔══██╗╚══██╔══╝██╔══██╗████╗  ██║██║██╔══██╗
  ╚███╔╝ ███████║██████╔╝   ██║   ███████║██╔██╗ ██║██║███████║
  ██╔██╗ ██╔══██║██╔══██╗   ██║   ██╔══██║██║╚██╗██║██║██╔══██║
 ██╔╝ ██╗██║  ██║██║  ██║   ██║   ██║  ██║██║ ╚████║██║██║  ██║
 ╚═╝  ╚═╝╚═╝  ╚═╝╚═╝  ╚═╝   ╚═╝   ╚═╝  ╚═╝╚═╝  ╚═══╝╚═╝╚═╝  ╚═╝

Edition:
##  @date 23/12/2026 by @author TsukiNi

File Name:
##  @file MainWindow.hpp

File Description:
##  Window of xdump: the profile opened, its pages and the output of the tasks
\**************************************************************/
#ifndef XDUMP_MAINWINDOW_H
    #define XDUMP_MAINWINDOW_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>     // _cold
    #include "ModulesPage.hpp"     // xdump::gui::ModulesPage
    #include "EditorPage.hpp"      // xdump::gui::EditorPage
    #include "SyncPage.hpp"        // xdump::gui::SyncPage
    #include "State.hpp"           // xdump::gui::State
    #include "Tasks.hpp"           // xdump::gui::Tasks
    #include <QStackedWidget>      // QStackedWidget
    #include <QMainWindow>         // QMainWindow
    #include <QCloseEvent>         // QCloseEvent
    #include <filesystem>          // std::filesystem::path
    #include <QLabel>              // QLabel

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class MainWindow: public QMainWindow {
    private:
        xdump::gui::State _state;
        xdump::gui::Tasks* _tasks = nullptr;
        xdump::gui::ModulesPage* _modules = nullptr;
        xdump::gui::EditorPage* _editor = nullptr;
        xdump::gui::SyncPage* _sync = nullptr;
        QStackedWidget* _pages = nullptr;
        QLabel* _profile = nullptr;

        // ---------- Pre-Function -------- //
        _cold QWidget* header_(void);
        void open_(const std::filesystem::path& folder);
        void choose_(void);
        void refresh_(void); // every page, after the profile changed

        // ------------ Function ---------- //
        inline void show_(const int page) {this->_pages->setCurrentIndex(page);};

    protected:
        // ---------- Pre-Function -------- //
        void closeEvent(QCloseEvent* event) override;

    public:
        // ---------- Constructor --------- //
        // `folder` empty: asked
        MainWindow(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& folder);
};

} // namespace end

#endif /* XDUMP_MAINWINDOW_H */
