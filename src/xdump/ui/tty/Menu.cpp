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
##  @file Menu.cpp

File Description:
##  Menu of the terminal: the modules, their state and what to do with them
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/tty/Menu.hpp"
#include <x/term/text/layout.hpp>
#include <functional>
#include <algorithm>
#include <sstream>
#include <array>

static constexpr int TWO_PANES = 70; // columns from which the details are shown beside the list

xdump::tty::Menu::Menu(xdump::workspace::Workspace& workspace, const x::term::Border border)
: _workspace{workspace}, _border{border}
{
    this->refresh();
}

void xdump::tty::Menu::refresh(void)
{
    this->_modules = this->_workspace.engine().status();
    this->_list.resize(this->_modules.size());
}

std::vector<std::string> xdump::tty::Menu::chosen(void) const
{
    std::vector<std::string> names;

    for (const xdump::plan::ModuleStatus& module: this->_modules)
        if (this->_checked.contains(module.name)) names.push_back(module.name);
    if (names.empty() && !this->_modules.empty()) names.push_back(this->_modules[this->_list.selected()].name);
    return names;
}

void xdump::tty::Menu::showPlan_(void)
{
    const std::vector<std::string> names = this->chosen();
    std::vector<std::string> lines;

    if (names.empty()) return;
    std::istringstream text(xdump::plan::shown_plan(this->_workspace.engine().apply(names), true));
    for (std::string line; std::getline(text, line);)
        lines.push_back(line);
    this->_dialog = x::term::Dialog::text("Plan", std::move(lines));
}

void xdump::tty::Menu::showTrust_(void)
{
    std::vector<std::string> lines = this->_workspace.engine().review();

    lines.emplace_back("");
    lines.emplace_back("A profile can run anything: approve it like you would a program.");
    this->_dialog = x::term::Dialog::confirm("Approve the profile?", std::move(lines));
    this->_trusting = true;
}

void xdump::tty::Menu::answer_(const x::term::Event& event)
{
    const x::term::Answer answer = this->_dialog->handle(event);

    if (answer == x::term::Answer::Open) return;
    const bool approving = this->_trusting && answer == x::term::Answer::Accepted;
    this->_dialog.reset();
    this->_trusting = false;
    if (!approving) return;
    this->_workspace.engine().approve();
    this->_message = "profile approved";
    this->refresh();
}

xdump::tty::Action xdump::tty::Menu::handle(const x::term::Event& event)
{
    if (x::term::is_key(event, "ctrl+c")) return xdump::tty::Action::Quit;
    try {
        if (this->_dialog.has_value()) {
            this->answer_(event);
            return xdump::tty::Action::None;
        }
        this->_message.clear();
        if (x::term::is_key(event, "q") || x::term::is_key(event, "escape")) return xdump::tty::Action::Quit;
        if (this->_list.handle(event)) return xdump::tty::Action::None;
        if (x::term::is_key(event, "space") && !this->_modules.empty()) {
            const std::string& name = this->_modules[this->_list.selected()].name;
            if (this->_checked.erase(name) == 0) (void)this->_checked.insert(name);
        } else if (x::term::is_key(event, "p")) this->showPlan_();
        else if (x::term::is_key(event, "t")) {
            if (this->_workspace.engine().trusted()) this->_message = "profile already approved";
            else this->showTrust_();
        } else if (x::term::is_key(event, "a") && !this->_modules.empty()) return xdump::tty::Action::Apply;
        else if (x::term::is_key(event, "r") && !this->_modules.empty()) return xdump::tty::Action::Revert;
    } catch (const utils::exception::IException& e) {
        // A broken module must not close the menu
        this->_dialog.reset();
        this->_trusting = false;
        this->_message = e.info();
    }
    return xdump::tty::Action::None;
}

void xdump::tty::Menu::drawDetails_(x::term::Grid& grid, const x::term::Rect& area, const x::term::Theme& theme) const
{
    if (this->_modules.empty()) return;

    const xdump::plan::ModuleStatus& module = this->_modules[this->_list.selected()];
    const x::term::Rect inside = x::term::draw_frame(grid, area, module.title, theme, this->_border);
    int row = inside.y;

    const std::function<void(const std::string&, const x::term::Tone)> write = [&](const std::string& text, const x::term::Tone tone) {
        for (const std::string& line: x::term::wrap_text(text, inside.w)) {
            if (row >= inside.y + inside.h) return;
            (void)grid.text(inside.x, row++, line, theme.style(tone), inside.w);
        }
    };

    write(module.description, x::term::Tone::Normal);
    write("", x::term::Tone::Normal);
    write("category: " + module.category, x::term::Tone::Muted);
    write("state: " + xdump::plan::state_name(module.state), x::term::Tone::Muted);
    if (module.applied) write("applied by xdump: r reverts it", x::term::Tone::Muted);
    if (module.optional) write("optional: only applied when chosen", x::term::Tone::Muted);
    for (const xdump::safety::Risk risk: module.risks)
        write("changes " + xdump::safety::risk_name(risk) + ": a confirmation is asked", x::term::Tone::Warn);
}

static x::term::Tone state_tone(const xdump::plan::State state)
{
    switch (state) {
        case xdump::plan::State::Set:    return x::term::Tone::Ok;
        case xdump::plan::State::Partly: return x::term::Tone::Warn;
        default:                         return x::term::Tone::Muted;
    }
}

std::optional<x::term::Point> xdump::tty::Menu::draw(x::term::Grid& grid, const x::term::Theme& theme)
{
    static const std::array<x::term::Hint, 6> HINTS = {{
        {"space", "check", {}},
        {"a", "apply", {}},
        {"r", "revert", {}},
        {"p", "plan", {}},
        {"t", "trust", {}},
        {"q", "quit", {}},
    }};
    const x::term::Size size = grid.size();
    const int height = std::max(size.rows - 2, 0);
    const int left = size.cols >= TWO_PANES ? size.cols / 2 : size.cols;
    const std::string note = this->_workspace.engine().trusted() ? "approved" : "not approved";

    grid.clear(theme.style());
    const x::term::Rect inside = x::term::draw_frame(grid, {0, 0, left, height}, this->_workspace.profile().name(), theme, this->_border, note);
    this->_list.draw(grid, inside, [this, &theme](const std::size_t i) {
        const xdump::plan::ModuleStatus& module = this->_modules[i];
        const std::string box = this->_checked.contains(module.name) ? "[x] " : "[ ] ";
        return x::term::ListRow{box + module.name, xdump::plan::state_name(module.state), state_tone(module.state)};
    }, theme);
    if (left < size.cols) this->drawDetails_(grid, {left, 0, size.cols - left, height}, theme);
    if (!this->_message.empty()) (void)grid.text(1, height, this->_message, theme.style(x::term::Tone::Warn), size.cols - 2);
    x::term::draw_hints(grid, {1, size.rows - 1, size.cols - 2, 1}, HINTS, theme);
    if (this->_dialog.has_value()) return this->_dialog->draw(grid, theme);
    return std::nullopt;
}
