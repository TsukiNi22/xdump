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
##  @file reader.cpp

File Description:
##  Unit tests of the reading of module.toml
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/profile/reader.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- values -------------------------------- */

TEST(Reader, ReadsValuesAndGivesTheFallback) {
    const x::app::Value table = {{"name", "x"}, {"on", true}, {"list", {"a", "b"}}};

    EXPECT_EQ(xdump::profile::read_string(table, "name", "f"), "x");
    EXPECT_EQ(xdump::profile::read_string(table, "none", "f", "y"), "y");
    EXPECT_TRUE(xdump::profile::read_bool(table, "on", "f", false));
    EXPECT_TRUE(xdump::profile::read_bool(table, "none", "f", true));
    EXPECT_EQ(xdump::profile::read_list(table, "list", "f"), (std::vector<std::string>{"a", "b"}));
    EXPECT_TRUE(xdump::profile::read_list(table, "none", "f").empty());
}

TEST(Reader, RefusesTheWrongTypes) {
    const x::app::Value table = {{"value", 3}, {"list", {1}}};
    const utils::exception::InternalCode code = utils::exception::InternalCode::Parser;

    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::read_string(table, "value", "f");}), code);
    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::read_bool(table, "value", "f", false);}), code);
    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::read_list(table, "value", "f");}), code);
    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::profile::read_list(table, "list", "f");}), code);
}

/* ----------------------------- read_module ----------------------------- */

// The module read from its module.toml
static xdump::profile::Module read_toml(const tests::tools::Machine& machine, const std::string& toml)
{
    machine.module("shell", toml);
    return xdump::profile::read_module(machine.profile() / "modules" / "shell");
}

TEST(Reader, DefaultsOfAnEmptyModule) {
    const tests::tools::Machine machine;
    const xdump::profile::Module module = read_toml(machine, "");

    EXPECT_EQ(module.name, "shell");
    EXPECT_EQ(module.title, "shell");
    EXPECT_EQ(module.category, "Other");
    EXPECT_FALSE(module.optional);
    EXPECT_FALSE(module.applyScript);
    EXPECT_FALSE(module.rootScript);
}

TEST(Reader, ReadsEveryEntry) {
    const tests::tools::Machine machine;
    const std::filesystem::path folder = machine.profile() / "modules" / "shell";

    tests::tools::write(folder / "apply.sh", "true\n");
    tests::tools::write(folder / "status.sh", "true\n");
    const xdump::profile::Module module = read_toml(machine,
        "optional = true\n"
        "[when]\nfamily = [\"fedora\"]\n"
        "[packages]\nall = [\"zsh\"]\narch = [\"zsh-completions\"]\n"
        "[flatpak]\napps = [\"org.example.App\"]\n"
        "[[files]]\nsource = \"files/zshrc\"\ntarget = \"~/.zshrc\"\nmode = \"link\"\n"
        "[[services]]\nname = \"podman.socket\"\n"
        "[[services]]\nname = \"sshd.service\"\nscope = \"system\"\n"
        "[script]\nroot = true\n");

    EXPECT_TRUE(module.optional);
    EXPECT_EQ(module.when.families, std::vector<std::string>{"fedora"});
    EXPECT_EQ(module.packages, std::vector<std::string>{"zsh"});
    EXPECT_EQ(module.familyPackages.at("arch"), std::vector<std::string>{"zsh-completions"});
    EXPECT_EQ(module.flatpaks, std::vector<std::string>{"org.example.App"});
    ASSERT_EQ(module.files.size(), 1u);
    EXPECT_EQ(module.files[0].mode, xdump::profile::FileMode::Link);
    ASSERT_EQ(module.services.size(), 2u);
    EXPECT_TRUE(module.services[0].user);
    EXPECT_FALSE(module.services[1].user);
    EXPECT_TRUE(module.applyScript);
    EXPECT_FALSE(module.revertScript);
    EXPECT_TRUE(module.statusScript);
    EXPECT_TRUE(module.rootScript);
}

TEST(Reader, ReadsTheDesktopEntries) {
    const tests::tools::Machine machine;

    const xdump::profile::Module module = read_toml(machine,
        "[theme]\ncolor-scheme = \"prefer-dark\"\nicons = \"Example\"\n"
        "[[settings]]\nschema = \"org.example\"\nkey = \"count\"\nvalue = 3\n"
        "[[settings]]\ndconf = \"/org/example/on\"\nvalue = true\n"
        "[[shortcuts]]\nname = \"Terminal\"\nbinding = \"<Super>t\"\ncommand = \"term --new\"\n");

    EXPECT_EQ(module.theme.colorScheme, "prefer-dark");
    EXPECT_EQ(module.theme.icons, "Example");
    ASSERT_EQ(module.settings.size(), 2u);
    EXPECT_EQ(module.settings[0].value, "3");
    EXPECT_TRUE(module.settings[1].schema.empty());
    EXPECT_EQ(module.settings[1].value, "true");
    ASSERT_EQ(module.shortcuts.size(), 1u);
    EXPECT_EQ(module.shortcuts[0].command, "term --new");
}

TEST(Reader, RefusesDangerousEntries) {
    const tests::tools::Machine machine;
    const std::vector<std::string> wrong = {
        "packages = [\"-y\"]\n",
        "packages = [\"a b\"]\n",
        "[[files]]\nsource = \"../secret\"\ntarget = \"~/x\"\n",
        "[[files]]\nsource = \"/etc/passwd\"\ntarget = \"~/x\"\n",
        "[[files]]\nsource = \"files/x\"\ntarget = \"relative\"\n",
        "[[files]]\nsource = \"files/x\"\ntarget = \"~/../x\"\n",
        "[[files]]\nsource = \"files/x\"\ntarget = \"/etc/../x\"\n",
        "[[files]]\nsource = \"files/x\"\ntarget = \"~/x\"\nmode = \"move\"\n",
        "[[services]]\nname = \"--now\"\n",
        "[[services]]\nname = \"a.service\"\nscope = \"all\"\n",
        "[names.fd]\nfedora = \"-x\"\n",
        "not toml",
        "[theme]\ncolor-scheme = \"blue\"\n",
        "[[settings]]\nschema = \"org.example\"\nkey = \"--help\"\nvalue = 1\n",
        "[[settings]]\ndconf = \"relative/path\"\nvalue = 1\n",
        "[[settings]]\nschema = \"org.example\"\nkey = \"k\"\n",
        "[[shortcuts]]\nname = \"x\"\ncommand = \"c\"\n",
        "[[shortcuts]]\nname = \"---\"\nbinding = \"<Super>a\"\ncommand = \"c\"\n",
    };

    for (const std::string& toml: wrong)
        EXPECT_EQ(tests::tools::thrown([&] {(void)read_toml(machine, toml);}), utils::exception::InternalCode::Parser) << toml;
}

/* ------------------------------ boot, login ---------------------------- */

TEST(Reader, ReadsTheBootAndLoginEntries) {
    const tests::tools::Machine machine;
    const xdump::profile::Module module = read_toml(machine,
        "[grub]\nGRUB_TIMEOUT = 2\nGRUB_DISABLE_RECOVERY = true\n[plymouth]\ntheme = \"spinner\"\n"
        "[boot]\norder = [\"Fedora\"]\n[[pam]]\nservice = \"sudo\"\nmodule = \"pam_u2f.so\"\n");

    ASSERT_EQ(module.grub.size(), 2u);
    EXPECT_EQ(module.grub[0].name, "GRUB_DISABLE_RECOVERY");
    EXPECT_EQ(module.grub[0].value, "true");
    EXPECT_EQ(module.grub[1].value, "2");
    EXPECT_EQ(module.plymouth, "spinner");
    EXPECT_EQ(module.bootOrder, std::vector<std::string>{"Fedora"});
    ASSERT_EQ(module.pam.size(), 1u);
    EXPECT_EQ(module.pam[0].control, "sufficient");
}

TEST(Reader, RefusesBootAndLoginEntriesThatCouldLockOut) {
    const tests::tools::Machine machine;
    const utils::exception::InternalCode code = utils::exception::InternalCode::Parser;

    for (const std::string& toml: {
        std::string("[grub]\nTIMEOUT = 2\n"),
        std::string("[grub]\nGRUB_CMDLINE_LINUX = \"$(x)\"\n"),
        std::string("[[pam]]\nservice = \"../x\"\nmodule = \"pam_a.so\"\n"),
        std::string("[[pam]]\nservice = \"sudo\"\nmodule = \"pam_permit.so\"\n"),
        std::string("[[pam]]\nservice = \"sudo\"\ncontrol = \"required\"\nmodule = \"pam_a.so\"\n"),
    })
        EXPECT_EQ(tests::tools::thrown([&](void) {(void)read_toml(machine, toml);}), code) << toml;
}
