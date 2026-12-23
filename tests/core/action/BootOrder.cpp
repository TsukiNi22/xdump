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
##  Tests of the order of the firmware boot entries
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/action/BootOrder.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------ BootOrder ------------------------------ */

// What efibootmgr prints with the order given
static std::string firmware(const std::string& order)
{
    return "BootCurrent: 0001\nTimeout: 1 seconds\nBootOrder: " + order + "\n"
        "Boot0000* Windows\tHD(1)\nBoot0001* Fedora\tHD(2)\nBoot0002  USB\n";
}

static void prepare(tests::tools::Machine& machine, const std::string& labels)
{
    machine.module("order", "[boot]\norder = [" + labels + "]\n");
    machine.listing({"order"});
    machine.host.answers = {{"efibootmgr", {0, firmware("0000,0001,0002"), false, false}}};
}

TEST(BootOrder, PutsTheNamedEntriesFirstAndRevertsIt) {
    tests::tools::Machine machine;
    prepare(machine, "\"Fedora\"");
    xdump::workspace::Workspace workspace = machine.workspace();
    workspace.engine().approve();
    const xdump::plan::Plan plan = workspace.engine().apply({"order"});

    ASSERT_EQ(plan.steps.size(), 1u);
    EXPECT_EQ(plan.steps[0].command, (std::vector<std::string>{"efibootmgr", "-q", "-o", "0001,0000,0002"}));
    EXPECT_TRUE(workspace.run(plan, "test-host", {}).ok());

    machine.host.answers = {{"efibootmgr", {0, firmware("0001,0000,0002"), false, false}}};
    workspace.engine().refresh();
    EXPECT_EQ(workspace.engine().status()[0].state, xdump::plan::State::Set);

    EXPECT_TRUE(workspace.run(workspace.engine().revert({"order"}), "test-host", {}).ok());
    EXPECT_TRUE(machine.host.asked("root: efibootmgr -q -o 0000,0001,0002"));
    EXPECT_TRUE(workspace.engine().journal().modules().empty());
}

TEST(BootOrder, SaysTheEntriesItCannotFind) {
    tests::tools::Machine machine;
    prepare(machine, "\"Windows\", \"Nothing\"");
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"order"});

    EXPECT_TRUE(plan.steps.empty());
    ASSERT_EQ(plan.notices.size(), 1u);
    EXPECT_EQ(plan.notices[0], "order: no boot entry named Nothing");
}

TEST(BootOrder, SkippedWithoutFirmwareEntries) {
    tests::tools::Machine machine;
    prepare(machine, "\"Fedora\"");
    machine.host.answers = {{"efibootmgr", {2, "", false, false}}};
    xdump::workspace::Workspace workspace = machine.workspace();

    const xdump::plan::Plan plan = workspace.engine().apply({"order"});

    EXPECT_TRUE(plan.steps.empty());
    EXPECT_EQ(plan.notices.size(), 1u);
}
