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
##  @file Tasks.hpp

File Description:
##  One long task of the window at a time, in its own thread, with the output it gives
\**************************************************************/
#ifndef XDUMP_TASKS_H
    #define XDUMP_TASKS_H
    //----------------------------------------------------------------//
    /* INCLUDE */
    #define _Attribute
    #include <utils/utils.hpp>             // _nodiscard, _cold
    #include "x/ui/widgets/controls.hpp"   // x::ui::show_toast
    #include "x/ui/widgets/basics.hpp"     // x::ui::Tone
    #include <x/design/Texts.hpp>          // x::design::Texts
    #include <x/app/job/Job.hpp>           // x::app::Job, x::app::JobWork
    #include <QPlainTextEdit>              // QPlainTextEdit
    #include <QProgressBar>                // QProgressBar
    #include <string_view>                 // std::string_view
    #include <functional>                  // std::function
    #include <QWidget>                     // QWidget
    #include <memory>                      // std::unique_ptr
    #include <string>                      // std::string
    #include <vector>                      // std::vector
    #include <QTimer>                      // QTimer
    #include <mutex>                       // std::mutex

namespace xdump::gui { // namespace start

//----------------------------------------------------------------//
/* CLASS */

class Tasks: public QWidget {
    private:
        const x::design::Texts& _texts;
        QPlainTextEdit* _log = nullptr;
        QProgressBar* _bar = nullptr;
        std::vector<std::function<void(bool busy)>> _listeners;
        std::function<void(void)> _done; // after a success
        std::vector<std::string> _lines; // of the work, not shown yet
        std::string _error;              // of the work
        std::mutex _lock;                // _lines, _error
        QTimer _timer;
        std::unique_ptr<x::app::Job> _job; // last: ended before the members its work uses

        // ---------- Pre-Function -------- //
        void flush_(void);
        void poll_(void);
        void tell_(const bool busy);

    public:
        // ---------- Pre-Function -------- //
        /* task */
        // `done` is called in the thread of the window when the work succeeded. Nothing when busy
        void start(x::app::JobWork work, std::function<void(void)> done);
        void append(std::string_view line); // from any thread
        void guard(const std::function<void(void)>& action); // errors are shown, never lost

        // ------------ Function ---------- //
        /* window */
        inline void say(const QString& text, const x::ui::Tone tone = x::ui::Tone::Ok) {x::ui::show_toast(this->window(), text, tone);};

        /* getter */
        _nodiscard inline bool busy(void) const {return this->_job != nullptr;};
        /* setter */
        inline void listen(std::function<void(bool busy)> listener) {this->_listeners.push_back(std::move(listener));};

        // ---------- Constructor --------- //
        explicit Tasks(const x::design::Texts& texts, QWidget* parent = nullptr);
};

} // namespace end

#endif /* XDUMP_TASKS_H */
