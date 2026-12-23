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
##  @file gsettings.cpp

File Description:
##  Tests of the values of gsettings and dconf
\**************************************************************/

#define _Attribute
#include <utils/utils.hpp>
#include "xdump/platform/linux/gnome/gsettings.hpp"
#include "tools/FakeHost.hpp"
#include <gtest/gtest.h>
#include <optional>
#include <string>
#include <vector>

/* ------------------------------ Gsettings ------------------------------ */

TEST(Gsettings, ValuesAreComparedWhateverTheirSpelling) {
    EXPECT_TRUE(xdump::platform::same_value("'Adwaita'", "Adwaita"));
    EXPECT_TRUE(xdump::platform::same_value("uint32 5", "5"));
    EXPECT_TRUE(xdump::platform::same_value("['a', 'b']", "['a','b']"));
    EXPECT_TRUE(xdump::platform::same_value("@as []", "[]"));
    EXPECT_FALSE(xdump::platform::same_value("['a b']", "['ab']"));
    EXPECT_FALSE(xdump::platform::same_value("true", "false"));
    EXPECT_FALSE(xdump::platform::same_value("", "''"));
}

TEST(Gsettings, StringsAreQuotedAndRead) {
    const std::string text = "it's a \\ test";

    EXPECT_EQ(xdump::platform::unquoted(xdump::platform::quoted(text)), text);
    EXPECT_EQ(xdump::platform::unquoted("true"), "true");
    EXPECT_EQ(xdump::platform::unquoted("\"a'b\""), "a'b");
}

TEST(Gsettings, ListsAreReadAndWritten) {
    const std::vector<std::string> items = {"/a/", "it's"};

    EXPECT_EQ(xdump::platform::list_items(xdump::platform::list_value(items)), items);
    EXPECT_EQ(xdump::platform::list_value({}), "@as []");
    EXPECT_TRUE(xdump::platform::list_items("@as []").empty());
}

TEST(Gsettings, ReadTellsAMissingKeyFromAnUnsetPath) {
    tests::tools::FakeHost host;
    host.settings["org.example key"] = "'value'";

    EXPECT_EQ(xdump::platform::read_setting(host, "org.example", "key"), std::optional<std::string>("'value'"));
    EXPECT_EQ(xdump::platform::read_setting(host, "org.example", "none"), std::nullopt);
    EXPECT_EQ(xdump::platform::read_setting(host, "", "/org/example/key"), std::optional<std::string>(""));
}

TEST(Gsettings, CommandsOfBothTools) {
    EXPECT_EQ(xdump::platform::write_command("s", "k", "v"), (std::vector<std::string>{"gsettings", "set", "s", "k", "v"}));
    EXPECT_EQ(xdump::platform::write_command("", "/p", "v"), (std::vector<std::string>{"dconf", "write", "/p", "v"}));
    EXPECT_EQ(xdump::platform::reset_command("", "/p"), (std::vector<std::string>{"dconf", "reset", "/p"}));
}
