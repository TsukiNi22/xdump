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
##  @file diff.cpp

File Description:
##  Difference between two texts, line by line, shown before a file is replaced
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/diff.hpp"
#include <algorithm>
#include <cstdint>
#include <vector>

// Every line, empty ones too
static std::vector<std::string_view> cut(std::string_view text)
{
    std::vector<std::string_view> lines;

    while (!text.empty()) {
        const std::size_t end = std::min(text.find('\n'), text.size());
        lines.push_back(text.substr(0, end));
        text.remove_prefix(std::min(end + 1, text.size()));
    }
    return lines;
}

// Longest common subsequence: kept[i] is true when the line i of `a` stays, same for `b`
static void match(const std::vector<std::string_view>& a, const std::vector<std::string_view>& b, std::vector<bool>& keptA, std::vector<bool>& keptB)
{
    const std::size_t width = b.size() + 1;
    std::vector<std::uint32_t> length((a.size() + 1) * width, 0);

    for (std::size_t i = a.size(); i-- > 0;)
        for (std::size_t j = b.size(); j-- > 0;)
            length[i * width + j] = (a[i] == b[j]) ? length[(i + 1) * width + j + 1] + 1 : std::max(length[(i + 1) * width + j], length[i * width + j + 1]);

    for (std::size_t i = 0, j = 0; i < a.size() && j < b.size();) {
        if (a[i] == b[j]) {keptA[i++] = true; keptB[j++] = true;}
        else if (length[(i + 1) * width + j] >= length[i * width + j + 1]) ++i;
        else ++j;
    }
}

std::string xdump::safety::line_diff(std::string_view before, std::string_view after, const std::size_t context)
{
    constexpr std::size_t limit = 2000; // lines of each text: the table has limit * limit cells

    if (before == after) return "";
    if (before.find('\0') != std::string_view::npos || after.find('\0') != std::string_view::npos) return "binary files differ";
    const std::vector<std::string_view> a = cut(before), b = cut(after);
    if (a.size() > limit || b.size() > limit) return "files differ (too long to show)";

    std::vector<bool> keptA(a.size(), false), keptB(b.size(), false);
    match(a, b, keptA, keptB);

    // One list of lines with their mark, then the unchanged ones far from a change are cut
    std::vector<std::pair<char, std::string_view>> lines;
    for (std::size_t i = 0, j = 0; i < a.size() || j < b.size();) {
        if (i < a.size() && !keptA[i]) lines.emplace_back('-', a[i++]);
        else if (j < b.size() && !keptB[j]) lines.emplace_back('+', b[j++]);
        else {lines.emplace_back(' ', a[i++]); ++j;}
    }

    std::vector<bool> shown(lines.size(), false);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (lines[i].first == ' ') continue;
        const std::size_t first = i - std::min(i, context);
        for (std::size_t k = first; k < std::min(i + context + 1, lines.size()); ++k)
            shown[k] = true;
    }

    std::string result;
    bool cutting = false;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (!shown[i]) {cutting = true; continue;}
        if (cutting && !result.empty()) result += "...\n";
        cutting = false;
        result += lines[i].first;
        result += ' ';
        result += lines[i].second;
        result += '\n';
    }
    if (result.empty()) return "only the ends of lines differ";
    return result;
}
