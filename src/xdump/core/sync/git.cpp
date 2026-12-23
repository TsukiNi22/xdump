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
##  @file git.cpp

File Description:
##  Git sync: the profile as a repository, secrets looked for before anything is committed or pushed
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/sync/git.hpp"
#include <x/app/settings/access.hpp>
#include <x/app/paths/files.hpp>
#include <system_error>
#include <optional>
#include <cstdlib>
#include <utility>
#include <ctime>
#include <map>
#include <set>

_noreturn static void failed(const std::string& why)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidAction, why);
}

static std::string trimmed(std::string text)
{
    while (!text.empty() && (text.back() == '\n' || text.back() == ' ' || text.back() == '\r'))
        text.pop_back();
    return text;
}

static std::vector<std::string> parts(const std::string& text, const char separator)
{
    std::vector<std::string> list;
    std::size_t start = 0;

    for (std::size_t end = text.find(separator); end != std::string::npos; end = text.find(separator, start)) {
        list.push_back(text.substr(start, end - start));
        start = end + 1;
    }
    if (start < text.size()) list.push_back(text.substr(start));
    return list;
}

std::vector<std::string> xdump::sync::GitSync::command_(const std::vector<std::string>& words) const
{
    std::vector<std::string> command = {"git", "-C", this->_folder.string(), "-c", "core.hooksPath=/dev/null",
        "-c", "core.fsmonitor=false", "-c", "protocol.ext.allow=never", "-c", "core.quotePath=false"};

    command.insert(command.end(), words.begin(), words.end());
    return command;
}

std::string xdump::sync::GitSync::output_(const std::vector<std::string>& words) const
{
    const x::app::CommandResult result = this->_host.query(this->command_(words));

    if (result.code != 0) failed("git " + words.front() + ": " + trimmed(result.output));
    if (result.truncated) failed("git " + words.front() + ": more than what can be read");
    return result.output;
}

bool xdump::sync::GitSync::repository(void) const
{
    std::error_code error;

    return std::filesystem::exists(this->_folder / ".git", error);
}

void xdump::sync::GitSync::checkRepository_(void) const
{
    if (!this->repository())
        failed(this->_folder.string() + ": not a git repository (see `xdump sync git <url>`)");
}

std::string xdump::sync::GitSync::remote(void) const
{
    // Without its own repository, git would answer for one above
    if (!this->repository()) return "";

    const x::app::CommandResult result = this->_host.query(this->command_({"remote", "get-url", "origin"}));
    return result.code == 0 ? trimmed(result.output) : std::string();
}

void xdump::sync::GitSync::setRemote(const std::string& url)
{
    if (!xdump::safety::is_token(url))
        throw utils::exception::ErrorException(utils::exception::InternalCode::InvalidArgument, "not a remote: '" + url + "'");
    if (!this->repository()) (void)this->output_({"init"});

    const bool known = !this->remote().empty();
    (void)this->output_({"remote", known ? "set-url" : "add", "origin", url});
}

std::vector<std::string> xdump::sync::GitSync::pending(void) const
{
    this->checkRepository_();

    const std::vector<std::string> entries = parts(this->output_({"status", "--porcelain", "-z", "--untracked-files=all"}), '\0');
    std::vector<std::string> files;

    // "XY path", followed by the old path for a rename or a copy
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (entries[i].size() < 4) continue;
        files.push_back(entries[i].substr(3));
        if (entries[i][0] == 'R' || entries[i][0] == 'C') ++i;
    }
    return files;
}

xdump::sync::Committed xdump::sync::GitSync::commit(const std::string& message)
{
    xdump::sync::Committed committed;
    const std::vector<std::string> files = this->pending();
    std::error_code error;

    if (files.empty()) return committed;
    for (const std::string& file: files) {
        const std::filesystem::path path = this->_folder / file;
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path, error))) continue; // removed, or a link

        const std::string reason = xdump::safety::secret_path(file);
        if (!reason.empty()) {committed.findings.push_back({file, 0, reason, true}); continue;}

        const std::optional<std::string> content = x::app::read_file(path);
        const std::vector<xdump::safety::Finding> found = xdump::safety::scan_text(content.value_or(""), file);
        committed.findings.insert(committed.findings.end(), found.begin(), found.end());
    }
    // A secret once in the history stays there: nothing is committed
    if (xdump::safety::blocks(committed.findings)) return committed;

    (void)this->output_({"add", "-A"});
    (void)this->output_({"commit", "-m", message});
    committed.done = true;
    return committed;
}

bool xdump::sync::GitSync::hasUpstream_(void) const
{
    return this->_host.query(this->command_({"rev-parse", "--abbrev-ref", "--symbolic-full-name", "@{upstream}"})).code == 0;
}

// The lines the commits add, per file
static std::map<std::string, std::string> added_lines(const std::string& log)
{
    std::map<std::string, std::string> added;
    std::string file;

    for (const std::string& line: parts(log, '\n')) {
        if (line.starts_with("+++ b/")) file = line.substr(6);
        else if (line == "+++ /dev/null") file.clear();
        else if (line.starts_with("+") && !file.empty()) added[file] += line.substr(1) + "\n";
    }
    return added;
}

xdump::sync::Outgoing xdump::sync::GitSync::outgoing(void) const
{
    this->checkRepository_();

    xdump::sync::Outgoing outgoing;
    outgoing.remote = this->remote();
    if (outgoing.remote.empty()) failed("no remote: give one with `xdump sync git <url>`");
    // No commit at all: nothing to send
    if (this->_host.query(this->command_({"rev-parse", "--verify", "--quiet", "HEAD"})).code != 0) return outgoing;

    const std::string range = this->hasUpstream_() ? "@{upstream}..HEAD" : "HEAD";
    outgoing.commits = static_cast<std::size_t>(std::strtoul(this->output_({"rev-list", "--count", range}).c_str(), nullptr, 10));
    if (outgoing.commits == 0) return outgoing;

    std::set<std::string> names;
    for (const std::string& name: parts(this->output_({"log", "-m", "--format=", "--name-only", range}), '\n'))
        if (!name.empty()) (void)names.insert(name);
    for (const std::string& name: names) {
        const std::string reason = xdump::safety::secret_path(name);
        if (!reason.empty()) outgoing.findings.push_back({name, 0, reason + " (in the commits to send)", true});
    }

    const x::app::CommandResult log = this->_host.query(this->command_({"log", "-m", "-p", "--root", "--no-color",
        "--no-ext-diff", "--no-textconv", "--format=", range}));
    if (log.code != 0 || log.truncated)
        outgoing.findings.push_back({"history", 0, "too much to look through: check it and push it with git", true});
    for (const auto &[file, content]: added_lines(log.output))
        for (xdump::safety::Finding finding: xdump::safety::scan_text(content, file)) {
            finding.line = 0; // of the added lines, not of the file
            outgoing.findings.push_back(std::move(finding));
        }

    outgoing.visibility = xdump::sync::remote_visibility(this->_host, outgoing.remote);
    return outgoing;
}

x::app::CommandResult xdump::sync::GitSync::push(const x::app::OutputLine& line)
{
    this->checkRepository_();
    return this->_host.run(this->command_({"push", "--set-upstream", "origin", "HEAD"}), line);
}

x::app::CommandResult xdump::sync::GitSync::pull(const x::app::OutputLine& line)
{
    this->checkRepository_();

    std::vector<std::string> words = {"pull", "--ff-only"};
    if (!this->hasUpstream_()) words.insert(words.end(), {"origin", "HEAD"});
    return this->_host.run(this->command_(words), line);
}

std::string xdump::sync::sync_message(void)
{
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
    char date[32] = {};

    (void)localtime_r(&now, &local);
    (void)std::strftime(date, sizeof(date), "%Y-%m-%d %H:%M", &local);
    return std::string("sync: ") + date;
}

// "owner/repository" of an address of github.com, empty: not one
static std::string github_slug(const std::string& url)
{
    const std::size_t at = url.find("github.com");

    if (at == std::string::npos || at + 11 >= url.size()) return "";
    std::string slug = url.substr(at + 11);
    while (slug.ends_with("/"))
        slug.pop_back();
    if (slug.ends_with(".git")) slug.resize(slug.size() - 4);
    return xdump::safety::is_token(slug) ? slug : std::string();
}

xdump::sync::Visibility xdump::sync::remote_visibility(xdump::host::IHost& host, const std::string& url)
{
    const std::string slug = github_slug(url);

    if (slug.empty()) return xdump::sync::Visibility::Unknown;
    const x::app::CommandResult result = host.query({"gh", "repo", "view", slug, "--json", "visibility"});
    const std::size_t start = result.output.find('{');
    const std::size_t end = result.output.rfind('}');
    if (result.code != 0 || start == std::string::npos || end == std::string::npos) return xdump::sync::Visibility::Unknown;

    const x::app::Value answer = x::app::Value::parse(result.output.substr(start, end - start + 1), nullptr, false);
    const std::string visibility = x::app::string_member(answer, "visibility");
    if (visibility == "PUBLIC") return xdump::sync::Visibility::Public;
    if (visibility == "PRIVATE" || visibility == "INTERNAL") return xdump::sync::Visibility::Private;
    return xdump::sync::Visibility::Unknown;
}
