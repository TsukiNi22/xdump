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
##  @file Journal.cpp

File Description:
##  Unit tests of the Journal
\**************************************************************/
#define _Attribute
#define _Exception
#include <utils/utils.hpp>
#include "xdump/core/plan/Journal.hpp"
#include "tools/FakeHost.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

/* ------------------------------- Journal ------------------------------- */

TEST(Journal, MissingFileIsEmpty) {
    const x::testkit::Sandbox sandbox;
    xdump::plan::Journal journal(sandbox.path("journal.json"));

    journal.load();

    EXPECT_TRUE(journal.modules().empty());
    EXPECT_TRUE(journal.records("base").empty());
    EXPECT_FALSE(journal.applied("base"));
}

TEST(Journal, KeepsWhatIsAppended) {
    const x::testkit::Sandbox sandbox;
    xdump::plan::Journal journal(sandbox.path("state/journal.json"));
    journal.append("base", {{"kind", "script"}});
    journal.append("base", {{"kind", "flatpak"}, {"app", "org.example.App"}});

    xdump::plan::Journal read(sandbox.path("state/journal.json"));
    read.load();

    ASSERT_EQ(read.records("base").size(), 2u);
    EXPECT_EQ(read.records("base")[1].value("app", ""), "org.example.App");
    EXPECT_EQ(read.modules(), std::vector<std::string>{"base"});
}

TEST(Journal, RemovingTheLastRecordForgetsTheModule) {
    const x::testkit::Sandbox sandbox;
    xdump::plan::Journal journal(sandbox.path("journal.json"));
    journal.append("base", {{"kind", "script"}});

    journal.remove("base", 3);
    journal.remove("other", 0);
    EXPECT_TRUE(journal.applied("base"));
    journal.remove("base", 0);
    EXPECT_FALSE(journal.applied("base"));
    EXPECT_TRUE(journal.modules().empty());
}

TEST(Journal, ABrokenFileIsKept) {
    const x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("journal.json"), "{ broken");
    xdump::plan::Journal journal(sandbox.path("journal.json"));

    EXPECT_EQ(tests::tools::thrown([&](void) {journal.load();}), utils::exception::InternalCode::Parser);
    EXPECT_EQ(tests::tools::read(sandbox.path("journal.json")), "{ broken");
}
