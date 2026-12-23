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
##  @file Request.cpp

File Description:
##  Unit tests of the Request
\**************************************************************/
#define _Arguments
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/Request.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <string>
#include <vector>

static xdump::cli::Request read(const std::vector<std::string>& argv)
{
    utils::arguments::ArgParser parser{"xdump"};

    xdump::cli::set_flags(parser);
    return xdump::cli::read_request(parser, argv);
}

/* ------------------------------- Request ------------------------------- */

TEST(Request, CommandAndWords) {
    const xdump::cli::Request request = read({"xdump", "apply", "shell", "git"});

    EXPECT_EQ(request.command, "apply");
    EXPECT_EQ(request.words, (std::vector<std::string>{"shell", "git"}));
    EXPECT_FALSE(request.has("yes"));
    EXPECT_EQ(request.value("confirm"), "");
}

TEST(Request, ValueFlagsTakeTheNextWord) {
    const xdump::cli::Request request = read({"xdump", "--profile", "apply", "status"});

    EXPECT_EQ(request.command, "status");
    EXPECT_EQ(request.value("profile"), "apply");
    EXPECT_TRUE(request.words.empty());
}

TEST(Request, FlagsAfterTheCommand) {
    const xdump::cli::Request request = read({"xdump", "apply", "--confirm", "my-host", "--yes", "--details"});

    EXPECT_EQ(request.command, "apply");
    EXPECT_EQ(request.value("confirm"), "my-host");
    EXPECT_TRUE(request.has("yes"));
    EXPECT_TRUE(request.has("details"));
}

TEST(Request, ShortProfileAndCommonFlags) {
    const xdump::cli::Request request = read({"xdump", "-p", "/setup", "status", "--json"});

    EXPECT_EQ(request.value("profile"), "/setup");
    EXPECT_TRUE(request.common.json);
}

TEST(Request, NoCommandIsTheMenu) {
    const xdump::cli::Request request = read({"xdump"});

    EXPECT_TRUE(request.command.empty());
    EXPECT_TRUE(request.words.empty());
}

TEST(Request, KnowsItsCommands) {
    const x::app::Completion completion = xdump::cli::completion_words();

    EXPECT_FALSE(xdump::cli::known_command("destroy"));
    for (const std::string& command: completion.commands) {
        EXPECT_TRUE(xdump::cli::known_command(command)) << command;
        EXPECT_NE(xdump::cli::help_text().find(command), std::string::npos) << command;
    }
    EXPECT_NE(std::find(completion.commands.begin(), completion.commands.end(), "revert"), completion.commands.end());
}
