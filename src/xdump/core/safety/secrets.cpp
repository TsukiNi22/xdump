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
##  @file secrets.cpp

File Description:
##  Secret filters of a profile: what is never exported, pushed or captured
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/secrets.hpp"
#include "xdump/core/safety/walk.hpp"
#include <x/app/paths/files.hpp>
#include <x/app/text.hpp>
#include <system_error>
#include <algorithm>
#include <optional>
#include <utility>
#include <cctype>
#include <array>

// Folders of keys, browser data and password managers
static constexpr std::array<std::string_view, 12> SECRET_FOLDERS = {".ssh", ".gnupg", ".aws", ".kube", ".password-store", ".mozilla",
    "google-chrome", "chromium", "BraveSoftware", "keyrings", "kwalletd", "Bitwarden"};

static constexpr std::array<std::string_view, 14> SECRET_NAMES = {"id_rsa", "id_dsa", "id_ecdsa", "id_ed25519", ".netrc", ".pgpass",
    ".git-credentials", ".npmrc", "credentials", "cookies", "logins.json", "key4.db", ".bash_history", ".zsh_history"};

static constexpr std::array<std::string_view, 7> SECRET_EXTENSIONS = {".pem", ".key", ".p12", ".pfx", ".kdbx", ".gpg", ".keystore"};

// <prefix, what>: a token is the prefix followed by MIN_TOKEN letters, digits, '-' or '_' at least
static constexpr std::array<std::pair<std::string_view, std::string_view>, 11> TOKENS = {{
    {"AKIA", "an AWS access key"},
    {"ghp_", "a GitHub token"},
    {"gho_", "a GitHub token"},
    {"ghu_", "a GitHub token"},
    {"ghs_", "a GitHub token"},
    {"github_pat_", "a GitHub token"},
    {"glpat-", "a GitLab token"},
    {"xoxb-", "a Slack token"},
    {"xoxp-", "a Slack token"},
    {"xoxa-", "a Slack token"},
    {"sk-", "an API key"},
}};
static constexpr std::size_t MIN_TOKEN = 16;

static constexpr std::array<std::string_view, 7> SECRET_WORDS = {"password", "passwd", "token", "secret", "api_key", "apikey", "api-key"};

// Values that are not secrets: "secret: true"
static constexpr std::array<std::string_view, 6> PLAIN_VALUES = {"true", "false", "yes", "no", "none", "null"};

// Endings of unit names, not of addresses: "wg-quick@wg0.service"
static constexpr std::array<std::string_view, 5> UNIT_SUFFIXES = {"service", "socket", "timer", "target", "mount"};

static bool word_char(const char c)
{
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_' || c == '-';
}

static std::string_view token_of(std::string_view line)
{
    for (const auto &[prefix, what]: TOKENS) {
        for (std::size_t at = line.find(prefix); at != std::string_view::npos; at = line.find(prefix, at + 1)) {
            std::size_t end = at + prefix.size();
            if (at > 0 && std::isalnum(static_cast<unsigned char>(line[at - 1]))) continue;
            while (end < line.size() && word_char(line[end])) ++end;
            if (end - at - prefix.size() >= MIN_TOKEN) return what;
        }
    }
    return "";
}

static bool quote_or_space(const char c)
{
    return c == '"' || c == '\'' || c == ' ' || c == '\t';
}

// "password = x", "API_KEY: x", not "password = $VARIABLE" nor an empty value
static bool assigns_secret(std::string_view lowered)
{
    for (const std::string_view word: SECRET_WORDS) {
        for (std::size_t at = lowered.find(word); at != std::string_view::npos; at = lowered.find(word, at + 1)) {
            std::size_t i = at + word.size();
            if (lowered.substr(0, at).ends_with("no")) continue; // NOPASSWD of sudoers
            while (i < lowered.size() && quote_or_space(lowered[i])) ++i;
            if (i >= lowered.size() || (lowered[i] != '=' && lowered[i] != ':')) continue;
            ++i;
            while (i < lowered.size() && (quote_or_space(lowered[i]) || lowered[i] == '=')) ++i;

            std::size_t end = i;
            while (end < lowered.size() && !quote_or_space(lowered[end]) && lowered[end] != ',' && lowered[end] != ';') ++end;
            const std::string_view value = lowered.substr(i, end - i);
            if (value.empty() || value.front() == '$' || value.front() == '{' || value.front() == '<') continue;
            if (std::ranges::find(PLAIN_VALUES, value) == PLAIN_VALUES.end()) return true;
        }
    }
    return false;
}

// "https://user:password@host"
static bool address_with_password(std::string_view line)
{
    const std::size_t scheme = line.find("://");
    if (scheme == std::string_view::npos) return false;

    const std::string_view rest = line.substr(scheme + 3);
    const std::string_view authority = rest.substr(0, rest.find_first_of("/ \t\"'"));
    const std::size_t at = authority.find('@');
    if (at == std::string_view::npos) return false;

    const std::size_t colon = authority.find(':');
    return colon < at && at > colon + 1 && authority[colon + 1] != '$';
}

static bool has_email(std::string_view line)
{
    for (std::size_t at = line.find('@'); at != std::string_view::npos; at = line.find('@', at + 1)) {
        std::size_t end = at + 1;
        while (end < line.size() && (word_char(line[end]) || line[end] == '.')) ++end;

        const std::string_view domain = line.substr(at + 1, end - at - 1);
        const std::size_t dot = domain.rfind('.');
        if (at == 0 || !word_char(line[at - 1]) || dot == std::string_view::npos || dot == 0) continue;

        const std::string_view suffix = domain.substr(dot + 1);
        const bool letters = std::ranges::all_of(suffix, [](const char c) {return std::isalpha(static_cast<unsigned char>(c)) != 0;});
        if (suffix.size() < 2 || !letters || std::ranges::find(UNIT_SUFFIXES, suffix) != UNIT_SUFFIXES.end()) continue;
        if (!domain.starts_with("example.") && domain.find("noreply") == std::string_view::npos) return true;
    }
    return false;
}

std::string xdump::safety::secret_path(const std::filesystem::path& relative)
{
    const std::string name = relative.filename().string();

    for (const std::filesystem::path& part: relative.parent_path())
        if (std::ranges::find(SECRET_FOLDERS, part.string()) != SECRET_FOLDERS.end()) return "keys, browser or password data";
    if (std::ranges::find(SECRET_FOLDERS, name) != SECRET_FOLDERS.end()) return "keys, browser or password data";
    if (name == ".env" || (name.starts_with(".env.") && name != ".env.example")) return "an environment file";
    if (std::ranges::find(SECRET_NAMES, name) != SECRET_NAMES.end()) return "a file of keys, passwords or history";
    if (std::ranges::find(SECRET_EXTENSIONS, x::app::lower(relative.extension().string())) != SECRET_EXTENSIONS.end()) return "a key file";
    // Tokens of gh and of the container registries
    const std::string folder = relative.parent_path().filename().string();
    if ((folder == "gh" && name == "hosts.yml") || (folder == ".docker" && name == "config.json")) return "a file of tokens";
    return "";
}

std::vector<xdump::safety::Finding> xdump::safety::scan_text(std::string_view content, const std::string& file)
{
    std::vector<xdump::safety::Finding> findings;
    std::size_t number = 0;

    if (content.find('\0') != std::string_view::npos) return findings;
    for (std::size_t start = 0; start < content.size();) {
        const std::size_t newline = content.find('\n', start);
        const std::size_t end = (newline == std::string_view::npos) ? content.size() : newline;
        const std::string_view line = content.substr(start, end - start);
        const std::string_view token = token_of(line);
        ++number;
        start = end + 1;

        if (line.find("-----BEGIN ") != std::string_view::npos && line.find("PRIVATE KEY") != std::string_view::npos)
            findings.push_back({file, number, "a private key", true});
        else if (!token.empty()) findings.push_back({file, number, std::string(token), true});
        else if (assigns_secret(x::app::lower(line))) findings.push_back({file, number, "a password or key", true});
        else if (address_with_password(line)) findings.push_back({file, number, "a password in an address", true});
        else if (has_email(line)) findings.push_back({file, number, "an e-mail address", false});
    }
    return findings;
}

std::vector<xdump::safety::Finding> xdump::safety::scan_folder(const std::filesystem::path& folder)
{
    std::vector<xdump::safety::Finding> findings;
    std::error_code error;

    for (const std::filesystem::path& relative: xdump::safety::folder_files(folder)) {
        const std::string name = relative.generic_string();
        const std::string reason = xdump::safety::secret_path(relative);
        if (!reason.empty()) {findings.push_back({name, 0, reason, true}); continue;}
        if (std::filesystem::is_symlink(folder / relative, error)) continue; // only its target is stored

        const std::optional<std::string> content = x::app::read_file(folder / relative);
        if (!content.has_value()) continue;
        std::vector<xdump::safety::Finding> found = xdump::safety::scan_text(*content, name);
        findings.insert(findings.end(), found.begin(), found.end());
    }
    return findings;
}

bool xdump::safety::blocks(const std::vector<xdump::safety::Finding>& findings)
{
    return std::ranges::any_of(findings, [](const xdump::safety::Finding& finding) {return finding.blocking;});
}
