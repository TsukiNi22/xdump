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
##  @file Profile.cpp

File Description:
##  Profile: xdump.toml and its modules, in the order they are applied
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/profile/Profile.hpp"
#include "xdump/core/safety/validate.hpp"
#include "xdump/core/profile/reader.hpp"
#include <x/app/settings/Document.hpp>
#include <algorithm>
#include <utility>
#include <set>

_noreturn static void invalid(const std::string& message)
{
    throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "xdump.toml: " + message);
}

static void visit(const std::string& name, const std::vector<xdump::profile::Module>& modules, std::set<std::string>& done, std::set<std::string>& open, std::vector<xdump::profile::Module>& sorted)
{
    if (done.contains(name)) return;
    if (!open.insert(name).second) invalid("modules need each other: " + name);

    auto it = std::find_if(modules.begin(), modules.end(), [&](const xdump::profile::Module& module) {return module.name == name;});
    if (it == modules.end()) invalid("needed module not in the profile: " + name);
    for (const std::string& need: it->needs)
        visit(need, modules, done, open, sorted);

    open.erase(name);
    done.insert(name);
    sorted.push_back(*it);
}

std::vector<xdump::profile::Module> xdump::profile::sort_modules(std::vector<xdump::profile::Module> modules)
{
    std::vector<xdump::profile::Module> sorted;
    std::set<std::string> done, open;

    for (const xdump::profile::Module& module: modules)
        visit(module.name, modules, done, open, sorted);
    return sorted;
}

// Conditions of xdump.toml add to the ones of the module: both must match
static void narrow(std::vector<std::string>& list, const std::vector<std::string>& other)
{
    if (other.empty()) return;
    if (list.empty()) {list = other; return;}
    std::erase_if(list, [&](const std::string& value) {return std::find(other.begin(), other.end(), value) == other.end();});
    if (list.empty()) list.push_back("never");
}

void xdump::profile::Profile::load(const std::filesystem::path& folder)
{
    x::app::Document document(folder / "xdump.toml", x::app::Format::Toml);
    if (!document.load())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Read, "no profile here (xdump.toml not found): " + folder.string());
    const x::app::Value& values = document.values();

    const std::string name = xdump::profile::read_string(values, "name", "xdump.toml", "profile");
    if (!xdump::safety::is_identifier(name)) invalid("name is lower case letters, digits, '-' and '_'");
    const xdump::profile::NameTable names = xdump::profile::read_names(values, "xdump.toml");
    const x::app::Value when = values.value("when", x::app::Value::object());

    std::vector<xdump::profile::Module> modules;
    std::set<std::string> seen;
    for (const std::string& entry: xdump::profile::read_list(values, "modules", "xdump.toml")) {
        if (!xdump::safety::is_identifier(entry)) invalid("invalid module name: '" + entry + "'");
        if (!seen.insert(entry).second) invalid("module listed twice: " + entry);

        xdump::profile::Module module = xdump::profile::read_module(folder / "modules" / entry);
        for (const auto &[common, families]: names)
            for (const auto &[family, package]: families)
                (void)module.names[common].try_emplace(family, package);
        if (when.contains(entry)) {
            const xdump::profile::Condition extra = xdump::profile::read_condition(x::app::Value{{"when", when.at(entry)}}, "xdump.toml");
            narrow(module.when.families, extra.families);
            narrow(module.when.desktops, extra.desktops);
        }
        modules.push_back(std::move(module));
    }

    std::set<std::string> shortcuts; // each one has its path, made from its name

    for (const xdump::profile::Module& module: modules)
        for (const xdump::profile::ShortcutEntry& entry: module.shortcuts)
            if (!shortcuts.insert(xdump::safety::slug(entry.name)).second) invalid("two shortcuts with the same name: " + entry.name);

    this->_folder = folder;
    this->_name = name;
    this->_description = xdump::profile::read_string(values, "description", "xdump.toml");
    this->_modules = xdump::profile::sort_modules(std::move(modules));
}

const xdump::profile::Module* xdump::profile::Profile::find(std::string_view name) const
{
    for (const xdump::profile::Module& module: this->_modules)
        if (module.name == name) return &module;
    return nullptr;
}
