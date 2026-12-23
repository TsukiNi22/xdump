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
##  @file ModulesPage.hpp

File Description:
##  Page of the modules: their state, the plan of an apply or a revert, then its run
\**************************************************************/
#ifndef XDUMP_MODULESPAGE_H
    #define XDUMP_MODULESPAGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _cold, _nodiscard
    #include "../../core/plan/Engine.hpp"  // xdump::plan::ModuleStatus
    #include "../../core/plan/Plan.hpp"    // xdump::plan::Plan
    #include "State.hpp"                   // xdump::gui::State
    #include "Tasks.hpp"                   // xdump::gui::Tasks
    #include <QTreeWidget>                 // QTreeWidget
    #include <QPushButton>                 // QPushButton
    #include <QWidget>                     // QWidget
    #include <memory>                      // std::shared_ptr
    #include <string>                      // std::string
    #include <vector>                      // std::vector
    #include <QLabel>                      // QLabel

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class ModulesPage: public QWidget {
    private:
        xdump::gui::State& _state;
        xdump::gui::Tasks& _tasks;
        QTreeWidget* _list = nullptr;
        QPushButton* _approve = nullptr;
        QLabel* _trust = nullptr;

        // ---------- Pre-Function -------- //
        _nodiscard std::vector<std::string> selected_(void) const; // the ticked ones
        void fill_(const std::vector<xdump::plan::ModuleStatus>& modules, const bool trusted);
        _nodiscard bool approve_(void); // false: not approved
        void plan_(const bool revert);
        void review_(std::shared_ptr<const xdump::plan::Plan> plan);
        void run_(std::shared_ptr<const xdump::plan::Plan> plan, const std::string& confirmation);

    public:
        // ---------- Pre-Function -------- //
        void refresh(void); // the state of every module, asked again

        // ---------- Constructor --------- //
        ModulesPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XDUMP_MODULESPAGE_H */
