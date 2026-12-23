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
##  @file Trust.cpp

File Description:
##  Unit tests of the TrustStore and of profile_digest
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/Trust.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

/* ----------------------------- TrustStore ------------------------------ */

TEST(TrustStore, ApprovalLastsUntilTheProfileChanges) {
    const tests::tools::Machine machine;
    xdump::safety::TrustStore trust(machine.state() / "trust.json");

    machine.listing({});
    EXPECT_FALSE(trust.approved(machine.profile()));
    trust.approve(machine.profile(), xdump::safety::profile_digest(machine.profile()));
    EXPECT_TRUE(trust.approved(machine.profile()));

    tests::tools::write(machine.profile() / "modules" / "new" / "apply.sh", "true\n");
    EXPECT_FALSE(trust.approved(machine.profile()));
}

TEST(TrustStore, ForgetsAProfile) {
    const tests::tools::Machine machine;
    xdump::safety::TrustStore trust(machine.state() / "trust.json");

    machine.listing({});
    trust.approve(machine.profile(), xdump::safety::profile_digest(machine.profile()));
    trust.forget(machine.profile());

    EXPECT_FALSE(trust.approved(machine.profile()));
}

TEST(TrustStore, BrokenFileApprovesNothingAndIsNotOverwritten) {
    const tests::tools::Machine machine;
    const std::filesystem::path file = machine.state() / "trust.json";
    xdump::safety::TrustStore trust(file);

    machine.listing({});
    tests::tools::write(file, "{broken");

    EXPECT_FALSE(trust.approved(machine.profile()));
    EXPECT_EQ(tests::tools::thrown([&] {trust.approve(machine.profile(), "x");}), utils::exception::InternalCode::Parser);
    EXPECT_EQ(tests::tools::read(file), "{broken");
}

/* --------------------------- profile_digest ---------------------------- */

TEST(ProfileDigest, FollowsContentsAndNamesNotGit) {
    const tests::tools::Machine machine;

    machine.listing({});
    const std::string first = xdump::safety::profile_digest(machine.profile());

    tests::tools::write(machine.profile() / ".git" / "HEAD", "ref\n");
    EXPECT_EQ(xdump::safety::profile_digest(machine.profile()), first);

    tests::tools::write(machine.profile() / "files" / "a", "a\n");
    const std::string second = xdump::safety::profile_digest(machine.profile());
    EXPECT_NE(second, first);

    std::filesystem::rename(machine.profile() / "files" / "a", machine.profile() / "files" / "b");
    EXPECT_NE(xdump::safety::profile_digest(machine.profile()), second);
}

TEST(ProfileDigest, NoFolder) {
    const tests::tools::Machine machine;

    EXPECT_EQ(tests::tools::thrown([&] {(void)xdump::safety::profile_digest(machine.profile());}), utils::exception::InternalCode::Read);
}
