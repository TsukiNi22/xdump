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
##  @file family.cpp

File Description:
##  Unit tests of the package managers of the families
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/platform/IFamily.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <memory>
#include <string>
#include <vector>

/* ------------------------------- Family -------------------------------- */

TEST(Family, DetectedFromOsRelease) {
    EXPECT_EQ(xdump::platform::detect_family("NAME=Fedora\nID=fedora\n"), "fedora");
    EXPECT_EQ(xdump::platform::detect_family("ID=\"ubuntu\"\nID_LIKE=debian\n"), "debian");
    EXPECT_EQ(xdump::platform::detect_family("ID=other\nID_LIKE=\"rhel fedora\"\n"), "fedora");
    EXPECT_EQ(xdump::platform::detect_family("ID=archlinux\n"), "arch");
    EXPECT_FALSE(xdump::platform::detect_family("ID=slackware\n").has_value());
    EXPECT_FALSE(xdump::platform::detect_family("").has_value());
}

TEST(Family, UnknownNameRefused) {
    EXPECT_EQ(tests::tools::thrown([](void) {(void)xdump::platform::make_family("suse");}),
        utils::exception::InternalCode::InvalidArgument);
}

TEST(Family, CommandsOfEachManager) {
    const std::vector<std::string> names = {"git"};

    EXPECT_EQ(xdump::platform::make_family("fedora")->installCommand(names), (std::vector<std::string>{"dnf", "install", "-y", "git"}));
    EXPECT_EQ(xdump::platform::make_family("debian")->installCommand(names), (std::vector<std::string>{"apt-get", "install", "-y", "git"}));
    EXPECT_EQ(xdump::platform::make_family("arch")->installCommand(names),
        (std::vector<std::string>{"pacman", "-S", "--needed", "--noconfirm", "git"}));
    EXPECT_EQ(xdump::platform::make_family("arch")->removeCommand(names),
        (std::vector<std::string>{"pacman", "-R", "--noconfirm", "git"}));
}

TEST(Family, ReadsTheInstalledPackages) {
    const std::unique_ptr<xdump::platform::IFamily> debian = xdump::platform::make_family("debian");

    EXPECT_EQ(debian->parseInstalled("git installed\nold config-files\n\n"), (xdump::platform::PackageSet{"git"}));
    EXPECT_EQ(xdump::platform::make_family("fedora")->parseInstalled("git\nzsh\n"), (xdump::platform::PackageSet{"git", "zsh"}));
}

TEST(Family, AnswerOfTheRepositories) {
    const std::unique_ptr<xdump::platform::IFamily> fedora = xdump::platform::make_family("fedora");
    const std::unique_ptr<xdump::platform::IFamily> debian = xdump::platform::make_family("debian");
    const std::unique_ptr<xdump::platform::IFamily> arch = xdump::platform::make_family("arch");

    EXPECT_FALSE(fedora->parseAvailable({1, "", false, false}).has_value());
    EXPECT_EQ(fedora->parseAvailable({0, "git\n", false, false}), (xdump::platform::PackageSet{"git"}));
    EXPECT_EQ(debian->parseAvailable({100, "Package: git\nVersion: 1\n", false, false}), (xdump::platform::PackageSet{"git"}));
    EXPECT_FALSE(debian->parseAvailable({100, "E: broken lists\n", false, false}).has_value());
    EXPECT_EQ(arch->parseAvailable({0, "Name            : git\nVersion : 1\n", false, false}), (xdump::platform::PackageSet{"git"}));
    EXPECT_TRUE(arch->parseAvailable({1, "error: package 'x' was not found\n", false, false}).value().empty());
}

TEST(Family, SplitsAndJoins) {
    EXPECT_EQ(xdump::platform::split_lines(" a \n\n b\n"), (std::vector<std::string>{"a", "b"}));
    EXPECT_EQ(xdump::platform::with_words({"a"}, {"b", "c"}), (std::vector<std::string>{"a", "b", "c"}));
}

TEST(Family, CommandOfTheBootMenu) {
    EXPECT_EQ(xdump::platform::make_family("fedora")->bootMenuCommand(),
        (xdump::platform::Words{"grub2-mkconfig", "-o", "/boot/grub2/grub.cfg"}));
    EXPECT_EQ(xdump::platform::make_family("debian")->bootMenuCommand(), xdump::platform::Words{"/usr/sbin/update-grub"});
    EXPECT_EQ(xdump::platform::make_family("arch")->bootMenuCommand(),
        (xdump::platform::Words{"grub-mkconfig", "-o", "/boot/grub/grub.cfg"}));
}
