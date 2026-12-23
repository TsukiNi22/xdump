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
##  @file editor.cpp

File Description:
##  Unit tests of the editing of a profile
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/profile/Profile.hpp"
#include "xdump/core/profile/editor.hpp"
#include "xdump/core/profile/reader.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

static xdump::profile::Module module_of(const tests::tools::Machine& machine, const std::string& name)
{
    return xdump::profile::read_module(machine.profile() / "modules" / name);
}

/* ------------------------------- SaveModule -------------------------------- */

TEST(SaveModule, FieldsWrittenAndCommentsKept) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "# kept comment\ntitle = \"Tools\"\npackages = [\"git\"]\n");
    xdump::profile::Module module = module_of(machine, "tools");

    module.description = "Command line";
    module.packages = {"git", "jq"};
    module.optional = true;
    xdump::profile::save_module(machine.profile(), module);

    const xdump::profile::Module read = module_of(machine, "tools");
    EXPECT_EQ(read.description, "Command line");
    EXPECT_EQ(read.packages.size(), 2u);
    EXPECT_TRUE(read.optional);
    EXPECT_NE(tests::tools::read(machine.profile() / "modules" / "tools" / "module.toml").find("# kept comment"), std::string::npos);
}

TEST(SaveModule, BrokenResultTakenBack) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");
    const std::string before = tests::tools::read(machine.profile() / "modules" / "tools" / "module.toml");
    xdump::profile::Module module = module_of(machine, "tools");

    module.needs = {"nothing"};

    EXPECT_TRUE(tests::tools::thrown([&machine, &module](void) {xdump::profile::save_module(machine.profile(), module);}).has_value());
    EXPECT_EQ(tests::tools::read(machine.profile() / "modules" / "tools" / "module.toml"), before);
}

TEST(SaveModule, DesktopWrittenThenTakenOut) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");
    xdump::profile::Module module = module_of(machine, "tools");

    module.theme.colorScheme = "prefer-dark";
    module.settings = {{"org.example", "count", "3"}, {"", "/org/example/on", "true"}};
    module.shortcuts = {{"Terminal", "<Super>t", "term"}};
    xdump::profile::save_module(machine.profile(), module);
    const xdump::profile::Module read = module_of(machine, "tools");

    EXPECT_EQ(read.theme.colorScheme, "prefer-dark");
    ASSERT_EQ(read.settings.size(), 2u);
    EXPECT_EQ(read.settings[1].key, "/org/example/on");
    ASSERT_EQ(read.shortcuts.size(), 1u);
    EXPECT_EQ(read.shortcuts[0].binding, "<Super>t");

    module.theme = {};
    module.settings.clear();
    module.shortcuts.clear();
    xdump::profile::save_module(machine.profile(), module);
    EXPECT_EQ(tests::tools::read(machine.profile() / "modules" / "tools" / "module.toml").find("shortcuts"), std::string::npos);
}

/* ------------------------------- CreateModule, RemoveModule -------------------------------- */

TEST(CreateModule, ListedAndEmpty) {
    const tests::tools::Machine machine;
    machine.listing({});

    xdump::profile::create_module(machine.profile(), "editor");

    xdump::profile::Profile profile;
    profile.load(machine.profile());
    EXPECT_NE(profile.find("editor"), nullptr);
}

TEST(CreateModule, BadOrTakenName) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");

    for (const std::string& name: {std::string("../out"), std::string("Tools"), std::string("tools")})
        EXPECT_EQ(tests::tools::thrown([&machine, &name](void) {xdump::profile::create_module(machine.profile(), name);}),
            utils::exception::InternalCode::InvalidArgument) << name;
}

TEST(RemoveModule, FolderIsKept) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");

    xdump::profile::remove_module(machine.profile(), "tools", machine.state() / "removed");

    EXPECT_FALSE(std::filesystem::exists(machine.profile() / "modules" / "tools"));
    EXPECT_TRUE(std::filesystem::exists(machine.state() / "removed" / "tools" / "module.toml"));
}

TEST(RemoveModule, NeededByAnother) {
    const tests::tools::Machine machine;
    machine.listing({"base", "tools"});
    machine.module("base", "title = \"Base\"\n");
    machine.module("tools", "title = \"Tools\"\nneeds = [\"base\"]\n");

    EXPECT_EQ(tests::tools::thrown([&machine](void) {xdump::profile::remove_module(machine.profile(), "base", machine.state() / "removed");}),
        utils::exception::InternalCode::InvalidAction);
}

/* ------------------------------- AddFile -------------------------------- */

TEST(AddFile, CopiedWithItsTarget) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");
    tests::tools::write(machine.home() / ".toolrc", "one\n");

    const xdump::profile::FileEntry entry = xdump::profile::add_file(machine.profile(), "tools", machine.home() / ".toolrc", machine.home());

    EXPECT_EQ(entry.source, "files/tools/toolrc");
    EXPECT_EQ(entry.target, "~/.toolrc");
    EXPECT_EQ(tests::tools::read(machine.profile() / entry.source), "one\n");
}

TEST(AddFile, OutOfTheHomeOrSecretRefused) {
    const tests::tools::Machine machine;
    machine.listing({"tools"});
    machine.module("tools", "title = \"Tools\"\n");
    tests::tools::write(machine.root() / "file", "x");
    tests::tools::write(machine.home() / ".env", "A=1\n");

    for (const std::filesystem::path& file: {machine.root() / "file", machine.home() / ".env", machine.home() / "missing"})
        EXPECT_EQ(tests::tools::thrown([&machine, &file](void) {(void)xdump::profile::add_file(machine.profile(), "tools", file, machine.home());}),
            utils::exception::InternalCode::InvalidArgument) << file;
}
