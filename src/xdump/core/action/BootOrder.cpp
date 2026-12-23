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
##  @file BootOrder.cpp

File Description:
##  Order of the firmware boot entries
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/BootOrder.hpp"
#include <algorithm>
#include <optional>
#include <utility>
#include <string>
#include <vector>

struct BootEntry {
    std::string id;    // "0001"
    std::string label; // "Fedora"
};

struct Firmware {
    std::vector<std::string> order;
    std::vector<BootEntry> entries;
};

static std::vector<std::string> split_ids(std::string_view text)
{
    std::vector<std::string> ids;

    while (!text.empty()) {
        const std::size_t end = text.find(',');
        std::string_view id = text.substr(0, end);
        while (!id.empty() && id.front() == ' ') id.remove_prefix(1);
        if (!id.empty()) ids.emplace_back(id);
        text.remove_prefix(end == std::string_view::npos ? text.size() : end + 1);
    }
    return ids;
}

static std::string joined(const std::vector<std::string>& ids)
{
    std::string text;

    for (const std::string& id: ids)
        text += (text.empty() ? "" : ",") + id;
    return text;
}

static bool listed(const std::vector<std::string>& ids, const std::string& id)
{
    return std::find(ids.begin(), ids.end(), id) != ids.end();
}

// "Boot0001* Fedora\tHD(...)": the label stops at the tab. nullopt: another line
static std::optional<BootEntry> entry_of(std::string_view line)
{
    constexpr std::string_view digits = "0123456789ABCDEFabcdef";

    if (!line.starts_with("Boot") || line.size() < 8) return std::nullopt;
    if (line.substr(4, 4).find_first_not_of(digits) != std::string_view::npos) return std::nullopt;

    std::string_view label = line.substr(8);

    if (label.starts_with('*')) label.remove_prefix(1);
    while (label.starts_with(' ')) label.remove_prefix(1);
    return BootEntry{std::string(line.substr(4, 4)), std::string(label.substr(0, label.find('\t')))};
}

// nullopt: no EFI firmware to read, or no efibootmgr
static std::optional<Firmware> read_firmware(const xdump::plan::Context& context)
{
    const x::app::CommandResult result = context.host.query({"efibootmgr"});
    constexpr std::string_view key = "BootOrder:";
    Firmware firmware;

    if (result.code != 0) return std::nullopt;
    for (const std::string& line: xdump::platform::split_lines(result.output)) {
        if (line.starts_with(key)) firmware.order = split_ids(std::string_view(line).substr(key.size()));
        else if (std::optional<BootEntry> entry = entry_of(line)) firmware.entries.push_back(std::move(*entry));
    }
    if (firmware.order.empty()) return std::nullopt;
    return firmware;
}

// The entries of the labels first, the others after as they were
static std::vector<std::string> wanted_order(const Firmware& firmware, const std::vector<std::string>& labels,
    std::vector<std::string>* missing)
{
    std::vector<std::string> order;

    for (const std::string& label: labels) {
        bool found = false;
        for (const BootEntry& entry: firmware.entries) {
            if (entry.label != label) continue;
            if (!listed(order, entry.id)) order.push_back(entry.id);
            found = true;
        }
        if (!found && missing) missing->push_back(label);
    }
    for (const std::string& id: firmware.order)
        if (!listed(order, id)) order.push_back(id);
    return order;
}

static xdump::plan::Step order_step(const std::string& module, const std::vector<std::string>& order)
{
    xdump::plan::Step step;

    step.module = module;
    step.title = "set the boot order " + joined(order);
    step.command = {"efibootmgr", "-q", "-o", joined(order)};
    step.root = true;
    return step;
}

void xdump::action::BootOrder::check(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::action::Tally& tally) const
{
    if (module.bootOrder.empty()) return;

    const std::optional<Firmware> firmware = read_firmware(context);

    ++tally.total;
    if (!firmware.has_value()) tally.unknown = true;
    else if (wanted_order(*firmware, module.bootOrder, nullptr) == firmware->order) ++tally.set;
}

void xdump::action::BootOrder::plan(const xdump::plan::Context& context, const xdump::profile::Module& module, xdump::plan::Plan& plan) const
{
    if (module.bootOrder.empty()) return;

    const std::optional<Firmware> firmware = read_firmware(context);

    if (!firmware.has_value()) {
        plan.notices.push_back(module.name + ": no boot order read from efibootmgr (not an EFI system?), skipped");
        return;
    }

    std::vector<std::string> missing;
    const std::vector<std::string> order = wanted_order(*firmware, module.bootOrder, &missing);

    for (const std::string& label: missing)
        plan.notices.push_back(module.name + ": no boot entry named " + label);
    if (order == firmware->order) return;

    xdump::plan::Step step = order_step(module.name, order);

    step.record = {{"kind", "boot-order"}, {"previous", joined(firmware->order)}, {"written", joined(order)}};
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}

void xdump::action::BootOrder::revert(const xdump::plan::Context& context, const xdump::profile::Module& module, const x::app::Value& record,
    const std::size_t index, xdump::plan::Plan& plan) const
{
    const std::optional<Firmware> firmware = read_firmware(context);

    if (!firmware.has_value()) {
        plan.notices.push_back(module.name + ": no boot order read from efibootmgr, the previous one stays in the journal");
        return;
    }

    std::vector<std::string> present;
    std::vector<std::string> order;

    for (const BootEntry& entry: firmware->entries)
        present.push_back(entry.id);
    // Entries gone since the apply are left out, the new ones kept at the end
    for (const std::string& id: split_ids(record.value("previous", "")))
        if (listed(present, id)) order.push_back(id);
    for (const std::string& id: firmware->order)
        if (!listed(order, id)) order.push_back(id);

    xdump::plan::Step step = order_step(module.name, order);

    step.consumes = index;
    plan.steps.push_back(std::move(step));
    plan.risks.insert(xdump::safety::Risk::Boot);
}
