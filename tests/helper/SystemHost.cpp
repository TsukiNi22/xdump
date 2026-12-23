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
##  @file SystemHost.cpp

File Description:
##  Unit tests of the SystemHost
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/helper/SystemHost.hpp"
#include "tools/Machine.hpp"
#include <x/testkit/FakeElevation.hpp>
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

// A program of the test, never one of the computer
static std::string script(const x::testkit::Sandbox& sandbox, const std::string& name, const std::string& body)
{
    const std::filesystem::path path = sandbox.path(name);

    tests::tools::write(path, "#!/bin/sh\n" + body);
    std::filesystem::permissions(path, std::filesystem::perms::owner_all);
    return path.string();
}

/* ------------------------------ SystemHost ----------------------------- */

TEST(SystemHost, QueryGivesTheCodeAndTheOutput) {
    const x::testkit::Sandbox sandbox;
    xdump::helper::SystemHost host(std::nullopt);

    const x::app::CommandResult result = host.query({script(sandbox, "tool", "echo \"$1\"\nexit 3\n"), "word"});

    EXPECT_EQ(result.code, 3);
    EXPECT_EQ(result.output, "word\n");
}

TEST(SystemHost, NothingToRun) {
    xdump::helper::SystemHost host(std::nullopt);

    EXPECT_EQ(host.query({}).code, -1);
    EXPECT_EQ(host.run({}, {}).code, -1);
}

TEST(SystemHost, RunGivesTheLinesAsTheyCome) {
    const x::testkit::Sandbox sandbox;
    xdump::helper::SystemHost host(std::nullopt);
    std::vector<std::string> lines;

    const x::app::CommandResult result = host.run({script(sandbox, "tool", "echo one\nprintf two\n")},
        [&](std::string_view line) {lines.emplace_back(line);});

    EXPECT_EQ(result.code, 0);
    EXPECT_EQ(lines, (std::vector<std::string>{"one", "two"}));
}

TEST(SystemHost, AMissingProgramIsReported) {
    const x::testkit::Sandbox sandbox;
    xdump::helper::SystemHost host(std::nullopt);

    const x::app::CommandResult result = host.run({sandbox.path("missing").string()}, {});

    EXPECT_NE(result.code, 0);
}

TEST(SystemHost, ElevatesThroughSudo) {
    x::testkit::Sandbox sandbox;
    const x::testkit::FakeElevation elevation(sandbox);
    xdump::helper::SystemHost host(x::app::Elevation::Sudo);

    const x::app::PrivilegedResult result = host.elevate({script(sandbox, "tool", "echo done\n")}, {});

    EXPECT_EQ(result.code, 0);
    EXPECT_FALSE(result.refused);
    ASSERT_EQ(elevation.calls().size(), 1u);
    EXPECT_NE(elevation.calls().front().find("tool"), std::string::npos);
}

TEST(SystemHost, ARefusedPasswordIsSaid) {
    x::testkit::Sandbox sandbox;
    const x::testkit::FakeElevation elevation(sandbox);
    elevation.refuse(true);
    xdump::helper::SystemHost host(x::app::Elevation::Sudo);

    const x::app::PrivilegedResult result = host.elevate({script(sandbox, "tool", "echo done\n")}, {});

    EXPECT_TRUE(result.refused);
    EXPECT_NE(result.code, 0);
}

TEST(SystemHost, NoWayToAskThePassword) {
    xdump::helper::SystemHost host(std::nullopt);
    std::string said;

    const x::app::PrivilegedResult result = host.elevate({"true"}, [&](std::string_view line) {said = line;});

    EXPECT_TRUE(result.refused);
    EXPECT_FALSE(said.empty());
}
