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
##  @file sync.cpp

File Description:
##  The sync command: a git repository or a folder, shown, set, pushed and pulled
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/sync/folder.hpp"
#include "xdump/core/sync/git.hpp"
#include "xdump/ui/cli/sync.hpp"
#include <x/app/paths/Paths.hpp>
#include <system_error>
#include <iostream>
#include <string>
#include <vector>

_noreturn static void usage(void)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument,
        "usage: xdump sync [folder <path> | git <url> | off | push | pull] [--keep local|remote]");
}

static void show_findings(const std::vector<xdump::safety::Finding>& findings, xdump::cli::Io& io)
{
    for (const xdump::safety::Finding& finding: findings)
        io.out << (finding.blocking ? "left out: " : "check:    ") << xdump::safety::finding_line(finding) << "\n";
}

static void show_review(const xdump::sync::FolderReview& review, xdump::cli::Io& io)
{
    for (const xdump::sync::Change& change: review.changes)
        io.out << (change.removal ? "  - " : "  + ") << change.file.string() << "\n";
    for (const std::filesystem::path& file: review.conflicts)
        io.out << "  ! " << file.string() << " (changed on both sides)\n";
}

static xdump::sync::Keep kept_side(const xdump::cli::Request& request)
{
    const std::string keep = request.value("keep");

    if (keep.empty()) return xdump::sync::Keep::Neither;
    if (keep == "local") return xdump::sync::Keep::Local;
    if (keep == "remote") return xdump::sync::Keep::Remote;
    usage();
}

static int folder_status(const xdump::sync::FolderPair& pair, xdump::cli::Io& io)
{
    const xdump::sync::FolderReview push = xdump::sync::review_folder(pair, xdump::sync::Direction::Push);

    io.out << "folder: " << pair.remote.string() << "\n" << "to push: " << push.changes.size() << "\n";
    show_review(push, io);
    show_findings(push.findings, io);
    std::error_code error;
    if (std::filesystem::is_regular_file(pair.remote / "xdump.toml", error)) {
        const xdump::sync::FolderReview pull = xdump::sync::review_folder(pair, xdump::sync::Direction::Pull);
        io.out << "to pull: " << pull.changes.size() << "\n";
        for (const xdump::sync::Change& change: pull.changes)
            io.out << (change.removal ? "  - " : "  + ") << change.file.string() << "\n";
    }
    io.out << std::flush;
    return OK;
}

static int folder_sync(const xdump::sync::FolderPair& pair, const xdump::sync::Direction direction,
    const xdump::cli::Request& request, xdump::cli::Io& io)
{
    const xdump::sync::FolderReview review = xdump::sync::review_folder(pair, direction, kept_side(request));
    const bool push = direction == xdump::sync::Direction::Push;

    show_findings(review.findings, io);
    show_review(review, io);
    if (!review.conflicts.empty()) {
        io.err << "files changed on both sides, nothing written: choose with --keep local or --keep remote" << std::endl;
        return KO;
    }
    if (!review.changes.empty() && !request.has("yes")
        && !xdump::cli::ask_yes(io, push ? "write these files to the folder?" : "write these files to the profile?")) {
        io.err << "nothing done" << (io.interactive ? "" : " (give --yes)") << std::endl;
        return KO;
    }
    // With no change too: what both sides hold is remembered
    const std::size_t files = xdump::sync::apply_folder(pair, review);

    io.out << files << " files " << (push ? "sent to " : "taken from ") << pair.remote.string() << "\n";
    if (review.waiting > 0) io.out << review.waiting << " files changed on the other side: `xdump sync " << (push ? "pull" : "push") << "`\n";
    if (!push && files > 0) io.out << "What the profile runs must be approved again before applying it\n";
    io.out << std::flush;
    return OK;
}

// The commit is automatic, a secret stops it
static bool commit_changes(xdump::sync::GitSync& git, xdump::cli::Io& io)
{
    const xdump::sync::Committed committed = git.commit(xdump::sync::sync_message());

    show_findings(committed.findings, io);
    if (committed.done) io.out << "committed" << std::endl;
    return !xdump::safety::blocks(committed.findings);
}

static std::string visibility_text(const xdump::sync::Visibility visibility)
{
    if (visibility == xdump::sync::Visibility::Public) return "PUBLIC: anyone can read it";
    if (visibility == xdump::sync::Visibility::Private) return "private";
    return "visibility unknown: make sure it is not public";
}

static int git_status(xdump::sync::GitSync& git, xdump::cli::Io& io)
{
    const std::string remote = git.remote();

    io.out << "git: " << (remote.empty() ? "no remote" : remote) << "\n";
    io.out << "to commit: " << git.pending().size() << "\n";
    if (!remote.empty()) {
        const xdump::sync::Outgoing outgoing = git.outgoing();
        io.out << "to push: " << outgoing.commits << " commits\n";
        show_findings(outgoing.findings, io);
        if (outgoing.commits > 0) io.out << "remote " << visibility_text(outgoing.visibility) << "\n";
    }
    io.out << std::flush;
    return OK;
}

static int git_push(xdump::sync::GitSync& git, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    if (!commit_changes(git, io)) {
        io.err << "not committed, nothing pushed: remove the secret, or keep the file out with .gitignore" << std::endl;
        return KO;
    }

    const xdump::sync::Outgoing outgoing = git.outgoing();
    if (outgoing.commits == 0) {
        io.out << "nothing to push" << std::endl;
        return OK;
    }
    io.out << outgoing.commits << " commits for " << outgoing.remote << " (" << visibility_text(outgoing.visibility) << ")\n";
    show_findings(outgoing.findings, io);
    if (xdump::safety::blocks(outgoing.findings)) {
        io.err << "not pushed: a secret in the commits, take it out of the history first" << std::endl;
        return KO;
    }
    // --yes never stands for the answer about a public repository
    const bool open = outgoing.visibility == xdump::sync::Visibility::Public;
    if ((open || !request.has("yes")) && !xdump::cli::ask_yes(io, open ? "push to this PUBLIC repository?" : "push?")) {
        io.err << "nothing sent" << (io.interactive || open ? "" : " (give --yes)") << std::endl;
        return KO;
    }

    const x::app::CommandResult result = git.push([&io](std::string_view line) {io.out << line << std::endl;});
    if (result.code == 0) return OK;
    io.err << "git push failed" << std::endl;
    return KO;
}

static int git_pull(xdump::sync::GitSync& git, xdump::cli::Io& io)
{
    if (!commit_changes(git, io)) io.out << "not committed: the changes stay as they are" << std::endl;

    const x::app::CommandResult result = git.pull([&io](std::string_view line) {io.out << line << std::endl;});
    if (result.code != 0) {
        io.err << "git pull failed: when both sides have commits, merge them with git" << std::endl;
        return KO;
    }
    io.out << "What the profile runs must be approved again when it changed" << std::endl;
    return OK;
}

int xdump::cli::sync_profile(xdump::host::IHost& host, xdump::workspace::Settings& settings, const std::filesystem::path& profile,
    const std::filesystem::path& state, const xdump::cli::Request& request, xdump::cli::Io& io)
{
    const std::string action = request.words.empty() ? "" : request.words.front();
    xdump::sync::GitSync git(host, profile);

    if (action == "folder" || action == "git") {
        if (request.words.size() != 2) usage();
        if (action == "git") {
            git.setRemote(request.words[1]);
            settings.setSyncFolder(profile, {});
            io.out << "git: " << git.remote() << std::endl;
        } else {
            const std::filesystem::path folder = std::filesystem::absolute(x::app::expand_home(request.words[1])).lexically_normal();
            settings.setSyncFolder(profile, folder);
            io.out << "folder: " << folder.string() << std::endl;
        }
        return OK;
    }
    if (request.words.size() > 1) usage();

    const std::filesystem::path folder = settings.syncFolder(profile);
    if (action == "off") {
        settings.setSyncFolder(profile, {});
        io.out << (git.repository() ? "folder forgotten, the git repository is left as it is" : "no sync") << std::endl;
        return OK;
    }
    if (!action.empty() && action != "push" && action != "pull") usage();

    if (!folder.empty()) {
        const xdump::sync::FolderPair pair{profile, folder, state};
        if (action.empty()) return folder_status(pair, io);
        return folder_sync(pair, action == "push" ? xdump::sync::Direction::Push : xdump::sync::Direction::Pull, request, io);
    }
    if (!git.repository()) {
        io.out << "no sync: `xdump sync git <url>` or `xdump sync folder <path>`" << std::endl;
        return action.empty() ? OK : KO;
    }
    if (action.empty()) return git_status(git, io);
    return action == "push" ? git_push(git, request, io) : git_pull(git, io);
}
