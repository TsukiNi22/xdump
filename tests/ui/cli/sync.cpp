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
##  @file sync.cpp

File Description:
##  Unit tests of the sync command
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/sync.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

namespace {

// A profile, its settings and the streams of the command
struct Command {
    tests::tools::Machine machine;
    xdump::workspace::Settings settings{machine.state() / "settings.json"};
    std::istringstream in;
    std::ostringstream out;
    std::ostringstream err;
    xdump::cli::Io io{in, out, err, false};

    Command()
    {
        this->machine.listing({});
    };

    inline int run(const std::vector<std::string>& words, const std::vector<std::string>& flags = {})
    {
        xdump::cli::Request request;

        request.words = words;
        for (const std::string& flag: flags)
            request.flags[flag] = "";
        return xdump::cli::sync_profile(this->machine.host, this->settings, this->machine.profile(), this->machine.state(), request, this->io);
    };
};

} // namespace

/* ------------------------------- SyncProfile -------------------------------- */

TEST(SyncProfile, FolderSetThenPushed) {
    Command command;
    const std::filesystem::path copy = command.machine.root() / "copy";

    EXPECT_EQ(command.run({"folder", copy.string()}), OK);
    EXPECT_EQ(command.run({"push"}), KO); // no answer possible, no --yes
    EXPECT_FALSE(std::filesystem::exists(copy));
    EXPECT_EQ(command.run({"push"}, {"yes"}), OK);
    EXPECT_TRUE(std::filesystem::exists(copy / "xdump.toml"));
}

TEST(SyncProfile, FolderForgotten) {
    Command command;

    EXPECT_EQ(command.run({"folder", (command.machine.root() / "copy").string()}), OK);
    EXPECT_EQ(command.run({"off"}), OK);
    EXPECT_TRUE(command.settings.syncFolder(command.machine.profile()).empty());
}

TEST(SyncProfile, NoSyncYet) {
    Command command;

    EXPECT_EQ(command.run({}), OK);
    EXPECT_EQ(command.run({"push"}), KO);
    EXPECT_NE(command.out.str().find("no sync"), std::string::npos);
}

TEST(SyncProfile, WrongWords) {
    Command command;

    for (const std::vector<std::string>& words: {std::vector<std::string>{"folder"}, {"nothing"}, {"push", "more"}})
        EXPECT_EQ(tests::tools::thrown([&command, &words](void) {(void)command.run(words);}),
            utils::exception::InternalCode::InvalidArgument) << words.front();
}
