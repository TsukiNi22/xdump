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
##  @file SystemHost.cpp

File Description:
##  Host of the real system: the only code that runs anything as root
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/helper/SystemHost.hpp"
#include <chrono>

x::app::CommandResult xdump::helper::SystemHost::query(const std::vector<std::string>& command)
{
    if (command.empty()) return {};

    x::app::CommandOptions options;
    options.timeout = std::chrono::minutes(2); // the repositories may be slow to answer
    options.limit = 8 * 1024 * 1024;
    return x::app::run_command(command.front(), std::vector<std::string>(command.begin() + 1, command.end()), options);
}

// Lines are given to `line` as they come, without the end of line
static void give_lines(std::string& pending, const x::app::OutputLine& line)
{
    for (std::size_t end = pending.find('\n'); end != std::string::npos; end = pending.find('\n')) {
        if (line) line(std::string_view(pending).substr(0, end));
        pending.erase(0, end + 1);
    }
}

x::app::CommandResult xdump::helper::SystemHost::run(const std::vector<std::string>& command, const x::app::OutputLine& line)
{
    x::app::CommandResult result;

    if (command.empty()) return result;
    try {
        // No timeout: an installation lasts as long as it lasts, the user can interrupt it
        x::app::Command program(command.front(), std::vector<std::string>(command.begin() + 1, command.end()));
        std::string pending;
        while (program.read(pending, std::chrono::milliseconds(200)))
            give_lines(pending, line);
        give_lines(pending, line);
        if (!pending.empty() && line) line(pending);
        result.code = program.wait();
    } catch (const utils::exception::IException& e) {
        result.output = e.info();
        if (line) line(result.output);
    }
    return result;
}

x::app::PrivilegedResult xdump::helper::SystemHost::elevate(const std::vector<std::string>& command, const x::app::OutputLine& line)
{
    x::app::PrivilegedResult result;

    if (!this->_elevation.has_value()) {
        result.refused = true;
        result.output = "no way to ask for the password (no sudo, no pkexec)";
        if (line) line(result.output);
        return result;
    }
    try {
        result = x::app::run_privileged(command, *this->_elevation, line);
    } catch (const utils::exception::IException& e) {
        result.output = e.info();
        if (line) line(result.output);
    }
    return result;
}
