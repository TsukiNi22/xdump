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
##  @file Journal.cpp

File Description:
##  Journal of what xdump changed, so a revert undoes that and nothing else
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/plan/Journal.hpp"
#include <x/app/paths/files.hpp>
#include <algorithm>
#include <string>

void xdump::plan::Journal::load(void)
{
    const std::optional<std::string> text = x::app::read_file(this->_file);

    this->_modules = x::app::Value::object();
    if (!text.has_value()) return;
    const x::app::Value content = x::app::Value::parse(*text, nullptr, false);
    if (content.is_discarded() || !content.is_object() || !content.value("modules", x::app::Value::object()).is_object())
        throw utils::exception::ErrorException(utils::exception::InternalCode::Parser, "broken journal, kept as it is: " + this->_file.string());
    this->_modules = content.value("modules", x::app::Value::object());
}

void xdump::plan::Journal::save_(void) const
{
    const x::app::Value content = {{"modules", this->_modules}};
    x::app::write_file(this->_file, content.dump(2) + "\n");
}

void xdump::plan::Journal::append(std::string_view module, const x::app::Value& record)
{
    this->_modules[std::string(module)].push_back(record);
    this->save_();
}

void xdump::plan::Journal::remove(std::string_view module, const std::size_t index)
{
    const std::string key(module);

    if (!this->_modules.contains(key) || index >= this->_modules.at(key).size()) return;
    (void)this->_modules.at(key).erase(index);
    if (this->_modules.at(key).empty()) (void)this->_modules.erase(key);
    this->save_();
}

void xdump::plan::Journal::mark(std::string_view module, const x::app::Value& like, const bool unfinished)
{
    const std::string key(module);
    bool changed = false;

    if (!this->_modules.contains(key) || !like.is_object()) return;
    for (x::app::Value& record: this->_modules.at(key)) {
        bool same = record.is_object();
        for (auto it = like.begin(); same && it != like.end(); ++it)
            same = record.contains(it.key()) && record.at(it.key()) == it.value();
        if (!same || record.value("unfinished", false) == unfinished) continue;
        if (unfinished) record["unfinished"] = true;
        else (void)record.erase("unfinished");
        changed = true;
    }
    if (changed) this->save_();
}

bool xdump::plan::Journal::unfinished(std::string_view module) const
{
    const x::app::Value list = this->records(module);

    return std::any_of(list.begin(), list.end(), [](const x::app::Value& record) {
        return record.is_object() && record.value("unfinished", false);
    });
}

x::app::Value xdump::plan::Journal::records(std::string_view module) const
{
    const std::string key(module);

    if (!this->_modules.contains(key) || !this->_modules.at(key).is_array()) return x::app::Value::array();
    return this->_modules.at(key);
}

std::vector<std::string> xdump::plan::Journal::modules(void) const
{
    std::vector<std::string> names;

    for (auto it = this->_modules.begin(); it != this->_modules.end(); ++it)
        names.push_back(it.key());
    return names;
}
