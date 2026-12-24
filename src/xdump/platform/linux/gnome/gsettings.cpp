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
##  @file gsettings.cpp

File Description:
##  The desktop settings of GNOME: gsettings keys and dconf paths
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include <array>

// "uint32 5", "@as []": the type written in front of a value
static std::string_view untyped(std::string_view value)
{
    static constexpr std::array<std::string_view, 8> types = {"byte ", "int16 ", "uint16 ", "int32 ", "uint32 ", "int64 ", "uint64 ", "double "};

    while (!value.empty() && (value.back() == '\n' || value.back() == ' '))
        value.remove_suffix(1);
    if (value.starts_with('@') && value.find(' ') != std::string_view::npos) return value.substr(value.find(' ') + 1);
    for (const std::string_view type: types)
        if (value.starts_with(type)) return value.substr(type.size());
    return value;
}

static bool quote(const char c) {return c == '\'' || c == '"';}

// The string starting at `index`, which is left on its closing quote
static std::string read_quoted(std::string_view value, std::size_t& index)
{
    const char end = value[index];
    std::string text;

    for (++index; index < value.size() && value[index] != end; ++index) {
        if (value[index] == '\\' && index + 1 < value.size()) ++index;
        text += value[index];
    }
    return text;
}

// One spelling for a value: a string without its quotes, a list without its spaces
static std::string normalized(std::string_view value)
{
    const std::string_view bare = untyped(value);

    if (bare.size() >= 2 && quote(bare.front()) && bare.back() == bare.front()) return xdump::platform::unquoted(bare);
    if (!bare.starts_with('[') && !bare.starts_with('(') && !bare.starts_with('{')) return std::string(bare);

    std::string text;

    for (std::size_t i = 0; i < bare.size(); ++i) {
        if (quote(bare[i])) text += xdump::platform::quoted(read_quoted(bare, i));
        else if (bare[i] != ' ') text += bare[i];
    }
    return text;
}

std::optional<std::string> xdump::platform::read_setting(xdump::host::IHost& host, const std::string& schema, const std::string& key)
{
    const std::vector<std::string> command = schema.empty()
        ? std::vector<std::string>{"dconf", "read", key}
        : std::vector<std::string>{"gsettings", "get", schema, key};
    const x::app::CommandResult result = host.query(command);

    if (result.code != 0 || result.truncated) return std::nullopt;

    std::string value = result.output;

    while (!value.empty() && (value.back() == '\n' || value.back() == ' '))
        value.pop_back();
    return value;
}

std::vector<std::string> xdump::platform::write_command(const std::string& schema, const std::string& key, const std::string& value)
{
    if (schema.empty()) return {"dconf", "write", key, value};
    return {"gsettings", "set", schema, key, value};
}

std::vector<std::string> xdump::platform::reset_command(const std::string& schema, const std::string& key)
{
    if (schema.empty()) return {"dconf", "reset", key};
    return {"gsettings", "reset", schema, key};
}

bool xdump::platform::same_value(std::string_view current, std::string_view wanted) // xstyle: ignore CPP-SINGLE-STATEMENT (normalized is internal)
{
    if (current.empty()) return wanted.empty(); // dconf reads nothing for an unset key, which is not the string ''
    return normalized(current) == normalized(wanted);
}

std::string xdump::platform::quoted(std::string_view text)
{
    std::string value = "'";

    for (const char c: text) {
        if (c == '\\' || c == '\'') value += '\\';
        value += c;
    }
    return value + "'";
}

std::string xdump::platform::unquoted(std::string_view value)
{
    const std::string_view bare = untyped(value);
    std::size_t index = 0;

    if (bare.size() < 2 || !quote(bare.front()) || bare.back() != bare.front()) return std::string(bare);
    return read_quoted(bare, index);
}

std::vector<std::string> xdump::platform::list_items(std::string_view value)
{
    const std::string_view bare = untyped(value);
    std::vector<std::string> items;

    for (std::size_t i = 0; i < bare.size(); ++i)
        if (quote(bare[i])) items.push_back(read_quoted(bare, i));
    return items;
}

std::string xdump::platform::list_value(const std::vector<std::string>& items)
{
    std::string value;

    if (items.empty()) return "@as []";
    for (const std::string& item: items)
        value += (value.empty() ? "[" : ", ") + xdump::platform::quoted(item);
    return value + "]";
}
