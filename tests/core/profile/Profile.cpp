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
##  Unit tests of the Profile and of sort_modules
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/profile/Profile.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#ifndef TESTS_PROFILES_DIR
    #error "TESTS_PROFILES_DIR is given by the tests CMakeLists"
#endif
#include <gtest/gtest.h>
#include <functional>
#include <filesystem>
#include <algorithm>
#include <string>
#include <vector>

/* ------------------------------- Profile ------------------------------- */

static std::vector<std::string> names_of(const std::vector<xdump::profile::Module>& modules)
{
    std::vector<std::string> names;

    for (const xdump::profile::Module& module: modules)
        names.push_back(module.name);
    return names;
}

TEST(Profile, LoadsModulesWithTheNeededOnesFirst) {
    const tests::tools::Machine machine;
    xdump::profile::Profile profile;

    machine.module("shell", "title = \"Shell\"\nneeds = [\"base\"]\n");
    machine.module("base", "title = \"Base\"\n");
    machine.listing({"shell", "base"});
    profile.load(machine.profile());

    EXPECT_EQ(profile.name(), "test");
    EXPECT_EQ(profile.folder(), machine.profile());
    EXPECT_EQ(names_of(profile.modules()), (std::vector<std::string>{"base", "shell"}));
    ASSERT_NE(profile.find("shell"), nullptr);
    EXPECT_EQ(profile.find("shell")->title, "Shell");
    EXPECT_EQ(profile.find("none"), nullptr);
}

TEST(Profile, NamesOfTheProfileDontWinOverTheOnesOfTheModule) {
    const tests::tools::Machine machine;
    xdump::profile::Profile profile;

    machine.module("base", "packages = [\"fd\", \"bat\"]\n[names.fd]\nfedora = \"fd-find\"\n");
    machine.listing({"base"}, "[names.fd]\nfedora = \"other\"\ndebian = \"fd-find\"\n");
    profile.load(machine.profile());

    EXPECT_EQ(profile.find("base")->names.at("fd").at("fedora"), "fd-find");
    EXPECT_EQ(profile.find("base")->names.at("fd").at("debian"), "fd-find");
}

TEST(Profile, ConditionsOfTheProfileNarrowTheOnesOfTheModule) {
    const tests::tools::Machine machine;
    xdump::profile::Profile profile;

    machine.module("both", "[when]\nfamily = [\"fedora\", \"debian\"]\n");
    machine.module("none", "[when]\nfamily = [\"fedora\"]\n");
    machine.module("free", "title = \"Free\"\n");
    machine.listing({"both", "none", "free"},
        "[when.both]\nfamily = [\"debian\", \"arch\"]\n[when.none]\nfamily = [\"arch\"]\n[when.free]\ndesktop = [\"gnome\"]\n");
    profile.load(machine.profile());

    EXPECT_EQ(profile.find("both")->when.families, std::vector<std::string>{"debian"});
    EXPECT_EQ(profile.find("none")->when.families, std::vector<std::string>{"never"});
    EXPECT_EQ(profile.find("free")->when.desktops, std::vector<std::string>{"gnome"});
}

TEST(Profile, NoProfileInTheFolder) {
    const tests::tools::Machine machine;
    xdump::profile::Profile profile;

    EXPECT_EQ(tests::tools::thrown([&] {profile.load(machine.profile());}), utils::exception::InternalCode::Read);
}

TEST(Profile, RefusesWhatIsWrong) {
    const tests::tools::Machine machine;
    xdump::profile::Profile profile;
    const std::function<void(void)> load = [&] {profile.load(machine.profile());};

    machine.module("base", "title = \"Base\"\n");
    tests::tools::write(machine.profile() / "xdump.toml", "name = \"My Profile\"\nmodules = []\n");
    EXPECT_EQ(tests::tools::thrown(load), utils::exception::InternalCode::Parser);
    machine.listing({"base", "base"});
    EXPECT_EQ(tests::tools::thrown(load), utils::exception::InternalCode::Parser);
    machine.listing({"../base"});
    EXPECT_EQ(tests::tools::thrown(load), utils::exception::InternalCode::Parser);
    machine.listing({"missing"});
    EXPECT_EQ(tests::tools::thrown(load), utils::exception::InternalCode::Parser);
}

/* ----------------------------- sort_modules ----------------------------- */

TEST(SortModules, KeepsTheOrderGivenOtherwise) {
    std::vector<xdump::profile::Module> modules(3);
    modules[0].name = "a";
    modules[1].name = "b";
    modules[2].name = "c";

    EXPECT_EQ(names_of(xdump::profile::sort_modules(modules)), (std::vector<std::string>{"a", "b", "c"}));
}

TEST(SortModules, UnknownNeedAndCycle) {
    std::vector<xdump::profile::Module> modules(2);
    modules[0].name = "a";
    modules[0].needs = {"z"};
    modules[1].name = "b";

    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::sort_modules(modules);}), utils::exception::InternalCode::Parser);
    modules[0].needs = {"b"};
    modules[1].needs = {"a"};
    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::sort_modules(modules);}), utils::exception::InternalCode::Parser);
}

TEST(Profile, TwoShortcutsOfOneNameRefused) {
    const tests::tools::Machine machine;
    const std::string shortcut = "[[shortcuts]]\nbinding = \"<Super>a\"\ncommand = \"c\"\nname = ";
    machine.module("one", shortcut + "\"Files\"\n");
    machine.module("two", shortcut + "\"files\"\n");
    machine.listing({"one", "two"});
    xdump::profile::Profile profile;

    EXPECT_EQ(tests::tools::thrown([&] {profile.load(machine.profile());}), utils::exception::InternalCode::Parser);
}

TEST(Profile, TheExampleLoadsAndItsFilesExist) {
    const std::filesystem::path folder = std::filesystem::path(TESTS_PROFILES_DIR) / "example";
    xdump::profile::Profile profile;

    profile.load(folder);

    EXPECT_EQ(profile.name(), "example");
    for (const xdump::profile::Module& module: profile.modules()) {
        EXPECT_FALSE(module.title.empty()) << module.name;
        for (const xdump::profile::FileEntry& entry: module.files)
            EXPECT_TRUE(std::filesystem::is_regular_file(folder / entry.source)) << entry.source;
    }
}
