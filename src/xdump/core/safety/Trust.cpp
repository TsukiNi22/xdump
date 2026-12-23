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
##  @file Trust.cpp

File Description:
##  A profile runs code: its approved content is remembered by a digest
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/Trust.hpp"
#include <x/app/settings/Document.hpp>
#include <x/security/crypto/bytes.hpp>
#include <x/security/crypto/hash.hpp>
#include <system_error>
#include <algorithm>
#include <utility>
#include <vector>

std::string xdump::safety::profile_digest(const std::filesystem::path& folder)
{
    std::vector<std::filesystem::path> files;
    std::error_code error;

    for (std::filesystem::recursive_directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
        if (it->path().filename() == ".git") {it.disable_recursion_pending(); continue;}
        if (it->is_symlink() || it->is_regular_file()) files.push_back(it->path());
    }
    if (error) throw utils::exception::ErrorException(utils::exception::InternalCode::Read, folder.string() + ": " + error.message());
    std::sort(files.begin(), files.end());

    std::string listing;
    for (const std::filesystem::path& file: files) {
        listing += file.lexically_relative(folder).generic_string();
        listing += '\0';
        // A link counts for what it points at: the target read at apply time is its own file or outside
        if (std::filesystem::is_symlink(file)) listing += "link:" + std::filesystem::read_symlink(file, error).generic_string();
        else listing += x::security::to_hex(x::security::sha256_file(file));
        listing += '\n';
    }
    return x::security::to_hex(x::security::sha256(listing));
}

bool xdump::safety::TrustStore::approved(const std::filesystem::path& profile) const
{
    try {
        x::app::Document document(this->_file, x::app::Format::Json);
        if (!document.load()) return false;
        const x::app::Value entries = document.values().value("approved", x::app::Value::object());
        const std::string key = std::filesystem::weakly_canonical(profile).string();
        if (!entries.contains(key) || !entries.at(key).is_string()) return false;
        return entries.at(key).get<std::string>() == xdump::safety::profile_digest(profile);
    } catch (const std::exception&) {
        return false;
    }
}

void xdump::safety::TrustStore::approve(const std::filesystem::path& profile, const std::string& digest)
{
    x::app::Document document(this->_file, x::app::Format::Json);
    (void)document.load();
    document.values()["approved"][std::filesystem::weakly_canonical(profile).string()] = digest;
    document.save();
}

void xdump::safety::TrustStore::forget(const std::filesystem::path& profile)
{
    x::app::Document document(this->_file, x::app::Format::Json);
    if (!document.load() || !document.values().contains("approved")) return;
    (void)document.values()["approved"].erase(std::filesystem::weakly_canonical(profile).string());
    document.save();
}
