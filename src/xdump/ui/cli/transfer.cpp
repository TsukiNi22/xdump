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
##  @file transfer.cpp

File Description:
##  Commands moving a profile: export, import, capture
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/capture/capture.hpp"
#include "xdump/core/sync/bundle.hpp"
#include "xdump/ui/cli/transfer.hpp"
#include <string>

_noreturn static void usage(const std::string& text)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "usage: xdump " + text);
}

// A path typed by the user, "~/" being its home
static std::filesystem::path typed_path(const std::string& word, const std::filesystem::path& home)
{
    if (word.starts_with("~/")) return home / word.substr(2);
    return std::filesystem::absolute(word).lexically_normal();
}

int xdump::cli::export_profile(const std::filesystem::path& profile, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (request.words.size() != 1) usage("export <file>");
    const std::filesystem::path file = std::filesystem::absolute(request.words.front()).lexically_normal();
    const xdump::sync::Exported done = xdump::sync::export_bundle(profile, file);

    for (const xdump::safety::Finding& finding: done.findings)
        io.out << (finding.blocking ? "left out: " : "check:    ") << xdump::safety::finding_line(finding) << "\n";
    io.out << done.files << " files of " << profile.string() << " written to " << file.string() << std::endl;
    return OK;
}

int xdump::cli::import_profile(const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (request.words.size() != 2) usage("import <file> <folder>");
    const std::filesystem::path folder = std::filesystem::absolute(request.words[1]).lexically_normal();
    const std::size_t files = xdump::sync::import_bundle(request.words[0], folder);

    // An imported profile is a program someone else may have written
    io.out << files << " files written to " << folder.string() << "\n"
           << "Read what it runs before applying it: xdump --profile " << folder.string() << " trust" << std::endl;
    return OK;
}

int xdump::cli::capture_machine(xdump::host::IHost& host, const xdump::workspace::System& system,
    const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (request.words.empty()) usage("capture <folder> [path...]");
    const std::filesystem::path folder = std::filesystem::absolute(request.words.front()).lexically_normal();
    xdump::capture::Options options{system.home, {}};

    for (std::size_t i = 1; i < request.words.size(); ++i)
        options.added.push_back(typed_path(request.words[i], system.home));
    const xdump::capture::Result result = xdump::capture::capture_profile(host, *xdump::platform::make_family(system.family), folder, options);

    for (const std::string& note: result.notes)
        io.out << note << "\n";
    io.out << folder.string() << ": " << result.packages << " packages, " << result.flatpaks << " flatpaks, "
           << result.files << " files, " << result.services << " services, "
           << result.settings << " settings, " << result.shortcuts << " shortcuts\n"
           << "Read it before sharing it, then: xdump --profile " << folder.string() << " plan" << std::endl;
    return OK;
}
