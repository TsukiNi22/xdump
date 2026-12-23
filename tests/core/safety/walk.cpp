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
##  @file walk.cpp

File Description:
##  Unit tests of the files of a folder
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/walk.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <vector>

/* ------------------------------- Folder files -------------------------------- */

TEST(FolderFiles, RelativeSortedWithoutGit) {
    x::testkit::Sandbox sandbox;
    const std::filesystem::path folder = sandbox.path("folder");
    tests::tools::write(folder / "b" / "two", "2");
    tests::tools::write(folder / "a", "1");
    tests::tools::write(folder / ".git" / "config", "x");
    std::filesystem::create_symlink("a", folder / "link");

    const std::vector<std::filesystem::path> expected = {"a", "b/two", "link"};

    EXPECT_EQ(xdump::safety::folder_files(folder), expected);
}

TEST(FolderFiles, MissingFolderThrows) {
    x::testkit::Sandbox sandbox;

    EXPECT_EQ(tests::tools::thrown([&sandbox](void) {(void)xdump::safety::folder_files(sandbox.path("none"));}),
        utils::exception::InternalCode::Read);
}
