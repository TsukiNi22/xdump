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
##  @file validate.cpp

File Description:
##  Unit tests of the validation of names and paths
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/validate.hpp"
#include "tools/Machine.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

/* ------------------------------ validate ------------------------------- */

TEST(Validate, Identifiers) {
    EXPECT_TRUE(xdump::safety::is_identifier("shell-2_x"));
    EXPECT_FALSE(xdump::safety::is_identifier(""));
    EXPECT_FALSE(xdump::safety::is_identifier("-shell"));
    EXPECT_FALSE(xdump::safety::is_identifier("Shell"));
    EXPECT_FALSE(xdump::safety::is_identifier("a/b"));
    EXPECT_FALSE(xdump::safety::is_identifier(std::string(65, 'a')));
}

TEST(Validate, Tokens) {
    EXPECT_TRUE(xdump::safety::is_token("libstdc++-devel"));
    EXPECT_TRUE(xdump::safety::is_token("org.gnome.Calculator"));
    EXPECT_FALSE(xdump::safety::is_token("-rf"));
    EXPECT_FALSE(xdump::safety::is_token("a;b"));
    EXPECT_FALSE(xdump::safety::is_token("a b"));
    EXPECT_FALSE(xdump::safety::is_token(""));
}

TEST(Validate, InsideAndUnder) {
    const tests::tools::Machine machine;
    const std::filesystem::path home = machine.home();

    (void)std::filesystem::create_directories(home);
    std::filesystem::create_directory_symlink("/etc", home / "out");

    EXPECT_TRUE(xdump::safety::is_inside("files/a"));
    EXPECT_FALSE(xdump::safety::is_inside("files/../../a"));
    EXPECT_FALSE(xdump::safety::is_inside("/a"));
    EXPECT_FALSE(xdump::safety::is_inside(""));
    EXPECT_TRUE(xdump::safety::is_under(home / "a" / "b", home));
    EXPECT_TRUE(xdump::safety::is_under(home, home));
    EXPECT_FALSE(xdump::safety::is_under(home / "out" / "x", home)); // followed through the link
    EXPECT_FALSE(xdump::safety::is_under(machine.root(), home));
}

TEST(Validate, NamesAndValuesOfBootAndLogin) {
    EXPECT_TRUE(xdump::safety::is_grub_name("GRUB_TIMEOUT"));
    EXPECT_FALSE(xdump::safety::is_grub_name("TIMEOUT"));
    EXPECT_FALSE(xdump::safety::is_grub_name("GRUB_a"));
    EXPECT_TRUE(xdump::safety::is_grub_value("quiet splash"));
    EXPECT_FALSE(xdump::safety::is_grub_value("a\"b"));
    EXPECT_FALSE(xdump::safety::is_grub_value("a\nb"));
    EXPECT_FALSE(xdump::safety::is_grub_value("$(x)"));
    EXPECT_TRUE(xdump::safety::is_pam_module("pam_u2f.so"));
    EXPECT_FALSE(xdump::safety::is_pam_module("pam_permit.so"));
    EXPECT_FALSE(xdump::safety::is_pam_module("/tmp/pam_a.so"));
    EXPECT_FALSE(xdump::safety::is_pam_module("a.so"));
    EXPECT_TRUE(xdump::safety::is_pam_argument("cue"));
    EXPECT_FALSE(xdump::safety::is_pam_argument("a b"));
    EXPECT_FALSE(xdump::safety::is_pam_argument("#"));
}
