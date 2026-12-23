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
##  @file EditorPage.hpp

File Description:
##  Page editing the modules of the profile with fields and tables, no TOML written by hand
\**************************************************************/
#ifndef XDUMP_EDITORPAGE_H
    #define XDUMP_EDITORPAGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>                   // _cold, _nodiscard
    #include "../../core/profile/Module.hpp"     // xdump::profile::Module
    #include "State.hpp"                         // xdump::gui::State
    #include "Tasks.hpp"                         // xdump::gui::Tasks
    #include <QPlainTextEdit>                    // QPlainTextEdit
    #include <QTableWidget>                      // QTableWidget
    #include <QListWidget>                       // QListWidget
    #include <functional>                        // std::function
    #include <QLineEdit>                         // QLineEdit
    #include <QCheckBox>                         // QCheckBox
    #include <QComboBox>                         // QComboBox
    #include <optional>                          // std::optional
    #include <QWidget>                           // QWidget
    #include <string>                            // std::string

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class EditorPage: public QWidget {
    private:
        xdump::gui::State& _state;
        xdump::gui::Tasks& _tasks;
        std::function<void(void)> _changed;              // the profile was written
        std::optional<xdump::profile::Module> _module;   // the one shown
        QListWidget* _list = nullptr;
        QWidget* _form = nullptr;

        /* fields */
        QLineEdit* _title = nullptr;
        QLineEdit* _description = nullptr;
        QLineEdit* _category = nullptr;
        QLineEdit* _needs = nullptr;
        QLineEdit* _families = nullptr;
        QLineEdit* _desktops = nullptr;
        QCheckBox* _optional = nullptr;
        QPlainTextEdit* _packages = nullptr;
        QPlainTextEdit* _fedora = nullptr;
        QPlainTextEdit* _debian = nullptr;
        QPlainTextEdit* _arch = nullptr;
        QPlainTextEdit* _flatpaks = nullptr;
        QTableWidget* _files = nullptr;
        QTableWidget* _services = nullptr;
        QComboBox* _scheme = nullptr;
        QLineEdit* _gtk = nullptr;
        QLineEdit* _icons = nullptr;
        QLineEdit* _cursor = nullptr;
        QTableWidget* _shortcuts = nullptr;
        QTableWidget* _settings = nullptr;

        // ---------- Pre-Function -------- //
        /* window */
        _cold QWidget* formPanel_(void);
        _cold QWidget* tablesPanel_(void);
        _cold QWidget* desktopPanel_(void);
        void show_(const std::string& name);
        void fill_(const xdump::profile::Module& module);
        _nodiscard xdump::profile::Module read_(void) const; // what the fields say

        /* profile */
        void changed_(const std::string& shown);
        void save_(void);
        void create_(void);
        void remove_(void);
        void addFile_(void);

    public:
        // ---------- Pre-Function -------- //
        void refresh(void); // the modules of the profile listed again

        // ---------- Constructor --------- //
        EditorPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, std::function<void(void)> changed, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XDUMP_EDITORPAGE_H */
