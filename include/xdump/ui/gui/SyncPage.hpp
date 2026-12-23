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
##  @file SyncPage.hpp

File Description:
##  Page of the sync of the profile: with a folder or a git repository
\**************************************************************/
#ifndef XDUMP_SYNCPAGE_H
    #define XDUMP_SYNCPAGE_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>              // _nodiscard
    #include "../../core/sync/folder.hpp"   // xdump::sync::Direction, xdump::sync::FolderPair
    #include "State.hpp"                    // xdump::gui::State
    #include "Tasks.hpp"                    // xdump::gui::Tasks
    #include <QPushButton>                  // QPushButton
    #include <functional>                   // std::function
    #include <QWidget>                      // QWidget
    #include <QLabel>                       // QLabel

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class SyncPage: public QWidget {
    private:
        xdump::gui::State& _state;
        xdump::gui::Tasks& _tasks;
        std::function<void(void)> _changed; // files of the profile were taken from the other side
        QLabel* _status = nullptr;
        QPushButton* _off = nullptr;
        QPushButton* _push = nullptr;
        QPushButton* _pull = nullptr;

        // ---------- Pre-Function -------- //
        _nodiscard xdump::sync::FolderPair pair_(void) const;
        void pulled_(void);
        void useFolder_(void);
        void useGit_(void);
        void syncFolder_(const xdump::sync::Direction direction);
        void pushGit_(void);
        void pullGit_(void);

    public:
        // ---------- Pre-Function -------- //
        void refresh(void);

        // ---------- Constructor --------- //
        SyncPage(xdump::gui::State& state, xdump::gui::Tasks& tasks, std::function<void(void)> changed, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XDUMP_SYNCPAGE_H */
