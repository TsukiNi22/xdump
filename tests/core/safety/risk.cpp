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
##  @file risk.cpp

File Description:
##  Unit tests of the paths that can lock the user out
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/risk.hpp"
#include <gtest/gtest.h>
#include <optional>

/* -------------------------------- risk --------------------------------- */

TEST(Risk, SensitivePaths) {
    EXPECT_EQ(xdump::safety::path_risk("/etc/pam.d/sudo"), xdump::safety::Risk::Login);
    EXPECT_EQ(xdump::safety::path_risk("/etc/sddm.conf"), xdump::safety::Risk::Login);
    EXPECT_EQ(xdump::safety::path_risk("/etc/udev/rules.d/90-x.rules"), xdump::safety::Risk::Udev);
    EXPECT_EQ(xdump::safety::path_risk("/boot/grub2/grub.cfg"), xdump::safety::Risk::Boot);
    EXPECT_EQ(xdump::safety::path_risk("/etc/default/grub"), xdump::safety::Risk::Boot);
    EXPECT_EQ(xdump::safety::path_risk("/etc/foo/../pam.d/login"), xdump::safety::Risk::Login);
}

TEST(Risk, OtherPaths) {
    EXPECT_EQ(xdump::safety::path_risk("~/.zshrc"), std::nullopt);
    EXPECT_EQ(xdump::safety::path_risk("/etc/pam.dx"), std::nullopt);
    EXPECT_EQ(xdump::safety::path_risk("/etc/motd"), std::nullopt);
    EXPECT_EQ(xdump::safety::path_risk("/bootleg"), std::nullopt);
}

TEST(Risk, Names) {
    EXPECT_EQ(xdump::safety::risk_name(xdump::safety::Risk::Boot), "boot");
    EXPECT_EQ(xdump::safety::risk_name(xdump::safety::Risk::Udev), "udev");
    EXPECT_EQ(xdump::safety::risk_name(xdump::safety::Risk::Login), "login");
}
