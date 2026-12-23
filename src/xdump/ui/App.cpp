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
##  @file App.cpp

File Description:
##  The program: the command line, then the command or the interface it asks for
\**************************************************************/
#define _Arguments
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/transfer.hpp"
#include "xdump/ui/tty/session.hpp"
#include "xdump/ui/cli/sync.hpp"
#include "xdump/ui/gui/gui.hpp"
#include "xdump/ui/App.hpp"
#include <x/term/tui/terminal/capabilities.hpp>
#include <x/term/tui/terminal/ITerminal.hpp>
#include <x/app/cli/completion.hpp>
#include <x/app/doctor/Doctor.hpp>
#include <x/app/paths/Paths.hpp>
#include <x/suite/doctor.hpp>
#include <x/term/doctor.hpp>
#include <iostream>
#include <optional>
#include <cstdlib>
#include <memory>

void xdump::ui::App::init(const int argc, const char* const argv[])
{
    this->_argv.assign(argv, argv + argc);
    xdump::cli::set_flags(this->_parser);
    this->_parser.setDescription(xdump::cli::help_text());
    this->_request = xdump::cli::read_request(this->_parser, this->_argv);
}

std::filesystem::path xdump::ui::App::profile_(const xdump::workspace::Settings& settings) const
{
    const char* environment = std::getenv("XDUMP_PROFILE");

    return xdump::workspace::find_profile(this->_request.value("profile"), environment != nullptr ? environment : "",
        settings, std::filesystem::current_path());
}

void xdump::ui::App::chooseProfile_(xdump::workspace::Settings& settings, xdump::cli::Io& io) const
{
    if (this->_request.words.empty()) {
        io.out << this->profile_(settings).string() << std::endl;
        return;
    }

    const std::filesystem::path folder = std::filesystem::canonical(x::app::expand_home(this->_request.words.front()));
    xdump::profile::Profile profile;

    profile.load(folder); // a broken profile is not chosen
    settings.setProfile(folder);
    io.out << "profile: " << profile.name() << " (" << folder.string() << ")" << std::endl;
}

int xdump::ui::App::doctor_(const xdump::workspace::Settings& settings, xdump::cli::Io& io) const
{
    std::filesystem::path folder;
    x::app::Doctor doctor;

    try {
        folder = this->profile_(settings);
    } catch (const utils::exception::IException&) {
        folder.clear(); // none chosen: said by the check
    }
    xdump::workspace::add_checks(doctor, folder);
    x::term::add_checks(doctor);
    x::suite::add_checks(doctor);

    const std::vector<x::app::Finding> findings = doctor.run();
    if (this->_request.common.json) io.out << x::app::report_json(findings).dump(2) << std::endl;
    else io.out << x::app::report_text(findings);
    return x::app::healthy(findings) ? OK : KO;
}

int xdump::ui::App::window_(xdump::workspace::Settings& settings)
{
    std::filesystem::path folder;

    try {
        folder = this->profile_(settings);
    } catch (const utils::exception::IException&) {
        if (!this->_request.value("profile").empty()) throw;
        folder.clear(); // none chosen: the window asks
    }
    return xdump::gui::run_gui(this->_host, settings, folder);
}

int xdump::ui::App::command_(const xdump::workspace::Settings& settings, xdump::cli::Io& io)
{
    xdump::workspace::Workspace workspace(this->_host, xdump::workspace::this_system(), this->profile_(settings));
    const std::string& command = this->_request.command;

    if (command == "plan") return xdump::cli::show_plan(workspace, this->_request, io);
    if (command == "apply") return xdump::cli::apply_modules(workspace, this->_request, io);
    if (command == "revert") return xdump::cli::revert_modules(workspace, this->_request, io);
    if (command == "trust") return xdump::cli::approve_profile(workspace, this->_request, io);
    if (command == "status" || !io.interactive) return xdump::cli::show_status(workspace, this->_request, io);

    const std::unique_ptr<x::term::ITerminal> terminal = x::term::make_terminal();
    return xdump::tty::run_session(workspace, *terminal, x::term::detect_capabilities("XDUMP_TTY"), io);
}

int xdump::ui::App::transfer_(const xdump::workspace::Settings& settings, xdump::cli::Io& io)
{
    const std::string& command = this->_request.command;

    if (command == "export") return xdump::cli::export_profile(this->profile_(settings), this->_request, io);
    if (command == "import") return xdump::cli::import_profile(this->_request, io);
    return xdump::cli::capture_machine(this->_host, xdump::workspace::this_system(), this->_request, io);
}

void xdump::ui::App::run(void)
{
    xdump::cli::Io io{std::cin, std::cout, std::cerr, x::term::is_terminal()};
    const std::string& command = this->_request.command;

    if (this->_request.common.version) {
        io.out << "xdump " << XDUMP_VERSION << std::endl;
        return;
    }
    if (!this->_request.common.completion.empty()) {
        const std::optional<x::app::Shell> shell = x::app::shell_named(this->_request.common.completion);
        if (shell.has_value()) io.out << x::app::completion_script(*shell, this->_parser, xdump::cli::completion_words());
        return;
    }
    if (!command.empty() && !xdump::cli::known_command(command))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
            "unknown command: " + command + " (see --help)");

    xdump::workspace::Settings settings(x::app::Paths("xdump").config() / "settings.json");
    settings.load();
    if (this->_request.common.doctor) this->_code = this->doctor_(settings, io);
    else if (command == "profile") this->chooseProfile_(settings, io);
    else if (command == "export" || command == "import" || command == "capture") this->_code = this->transfer_(settings, io);
    else if (command == "sync")
        this->_code = xdump::cli::sync_profile(this->_host, settings, this->profile_(settings), x::app::Paths("xdump").state(),
            this->_request, io);
    else if (command.empty() && this->_request.common.interface == x::app::Interface::Gui) this->_code = this->window_(settings);
    else this->_code = this->command_(settings, io);
}
