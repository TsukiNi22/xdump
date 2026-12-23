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
##  @file Request.cpp

File Description:
##  Command line of xdump: its flags, its command and the words after it
\**************************************************************/
#define _Arguments
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/Request.hpp"
#include <algorithm>
#include <utility>
#include <array>

// The flags followed by a value: the word after them is not a command
static constexpr std::array<std::string_view, 4> VALUE_FLAGS = {"--profile", "--confirm", "--completion", "--keep"};

// <name, what it does>
static constexpr std::array<std::pair<std::string_view, std::string_view>, 10> COMMANDS = {{
    {"status", "state of every module"},
    {"plan", "what apply would do (plan [module...])"},
    {"apply", "set the modules (apply [module...])"},
    {"revert", "undo what xdump changed (revert [module...])"},
    {"trust", "show the scripts and root actions of the profile, and approve them"},
    {"profile", "show or choose the profile (profile [folder])"},
    {"export", "write the profile as one file (export <file>)"},
    {"import", "unpack such a file (import <file> <folder>)"},
    {"capture", "a new profile from this machine (capture <folder> [path...])"},
    {"sync", "keep the profile in git or a folder (sync [folder <path> | git <url> | off | push | pull])"},
}};

std::string xdump::cli::Request::value(const std::string& flag) const
{
    const std::map<std::string, std::string>::const_iterator it = this->flags.find(flag);

    return it == this->flags.end() ? std::string() : it->second;
}

void xdump::cli::set_flags(utils::arguments::ArgParser& parser)
{
    parser.setDefaultUsage();
    x::app::add_common_flags(parser, x::app::CommonFlag::Tty | x::app::CommonFlag::Gui | x::app::CommonFlag::Json | x::app::CommonFlag::Doctor
        | x::app::CommonFlag::Completion | x::app::CommonFlag::Version);
    parser.setFlag("profile", {"p", "", "profile", ""}, {{"folder", true, utils::arguments::defaultTrueParsingHook}}, "Profile to use (default: the chosen one)");
    parser.setFlag("yes", {"y", "", "yes", ""}, {}, "Don't ask before applying (a risky plan still needs --confirm)");
    parser.setFlag("confirm", {"", "", "confirm", ""}, {{"host", true, utils::arguments::defaultTrueParsingHook}}, "Name of this computer: confirms a risky plan");
    parser.setFlag("details", {"", "", "details", ""}, {}, "Show the differences of the files");
    parser.setFlag("keep", {"", "", "keep", ""}, {{"side", true, utils::arguments::defaultTrueParsingHook}}, "Side kept when a file changed on both (sync): local or remote");
}

xdump::cli::Request xdump::cli::read_request(const utils::arguments::ArgParser& parser, const std::vector<std::string>& argv)
{
    std::vector<std::string> flags = {argv.empty() ? std::string("xdump") : argv.front()};
    xdump::cli::Request request;
    bool value = false;

    for (std::size_t i = 1; i < argv.size(); ++i) {
        const std::string& argument = argv[i];
        if (!value && (argument.empty() || argument.front() != '-')) {
            if (request.command.empty()) request.command = argument;
            else request.words.push_back(argument);
            continue;
        }
        value = !value && (argument == "-p" || std::ranges::find(VALUE_FLAGS, argument) != VALUE_FLAGS.end());
        flags.push_back(argument);
    }

    const utils::arguments::ParsedUsages parsed = parser.parse(flags);
    if (!parsed.empty()) {
        for (const auto &[id, option, values]: parsed.front().arguments) {
            if (!option) request.flags[id] = values.empty() ? "" : values.front();
        }
    }
    request.common = x::app::read_common(parsed);
    return request;
}

bool xdump::cli::known_command(std::string_view command)
{
    return std::ranges::any_of(COMMANDS, [command](const std::pair<std::string_view, std::string_view>& entry) {return entry.first == command;});
}

std::string xdump::cli::help_text(void)
{
    std::string text = "Rebuilds a Linux setup from a profile. Without a command: the menu.\n";

    for (const auto &[name, description]: COMMANDS)
        text += "  " + std::string(name) + std::string(10 - name.size(), ' ') + std::string(description) + "\n";
    return text;
}

x::app::Completion xdump::cli::completion_words(void)
{
    x::app::Completion completion{"xdump", {}, {}};

    for (const auto &[name, description]: COMMANDS)
        completion.commands.emplace_back(name);
    completion.values["completion"] = {"bash", "zsh", "fish"};
    return completion;
}
