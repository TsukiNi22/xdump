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
##  @file bundle.cpp

File Description:
##  Unit tests of the profile as one file
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/sync/bundle.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

static void profile_at(const std::filesystem::path& folder)
{
    tests::tools::write(folder / "xdump.toml", "name = \"test\"\nmodules = []\n");
    tests::tools::write(folder / "files" / "run.sh", "echo\n");
    std::filesystem::permissions(folder / "files" / "run.sh", std::filesystem::perms::owner_exec, std::filesystem::perm_options::add);
}

// A bundle written by hand, with xdump.toml and one more file
static std::string bundle_with(const std::string& path)
{
    return "{\"format\":\"xdump-bundle\",\"version\":1,\"files\":[{\"path\":\"xdump.toml\",\"data\":\"\"},"
        "{\"path\":\"" + path + "\",\"data\":\"eA==\"}]}";
}

/* ------------------------------- Export -------------------------------- */

TEST(ExportBundle, ImportGivesTheSameProfile) {
    x::testkit::Sandbox sandbox;
    profile_at(sandbox.path("profile"));

    const xdump::sync::Exported done = xdump::sync::export_bundle(sandbox.path("profile"), sandbox.path("bundle.json"));
    const std::size_t written = xdump::sync::import_bundle(sandbox.path("bundle.json"), sandbox.path("copy"));

    EXPECT_EQ(done.files, 2u);
    EXPECT_TRUE(done.findings.empty());
    EXPECT_EQ(written, 2u);
    EXPECT_EQ(tests::tools::read(sandbox.path("copy") / "files" / "run.sh"), "echo\n");
    EXPECT_NE(std::filesystem::status(sandbox.path("copy") / "files" / "run.sh").permissions() & std::filesystem::perms::owner_exec,
        std::filesystem::perms::none);
}

TEST(ExportBundle, SecretsAndLinksStayHere) {
    x::testkit::Sandbox sandbox;
    profile_at(sandbox.path("profile"));
    tests::tools::write(sandbox.path("profile") / "files" / ".env", "A=1\n");
    tests::tools::write(sandbox.path("profile") / "files" / "rc", "password = abcdef\n");
    std::filesystem::create_symlink("run.sh", sandbox.path("profile") / "files" / "link");

    const xdump::sync::Exported done = xdump::sync::export_bundle(sandbox.path("profile"), sandbox.path("bundle.json"));

    EXPECT_EQ(done.files, 2u);
    EXPECT_EQ(done.findings.size(), 3u);
    EXPECT_EQ(tests::tools::read(sandbox.path("bundle.json")).find(".env"), std::string::npos);
}

TEST(ExportBundle, NotAProfile) {
    x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("folder") / "file", "x");

    EXPECT_EQ(tests::tools::thrown([&sandbox](void) {(void)xdump::sync::export_bundle(sandbox.path("folder"), sandbox.path("out"));}),
        utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- Import -------------------------------- */

TEST(ImportBundle, PathOutOfTheFolderWritesNothing) {
    x::testkit::Sandbox sandbox;

    for (const std::string& path: {std::string("../out"), std::string("/tmp/out"), std::string("files/.git/hooks/x"),
            std::string("xdump.toml"), std::string("xdump.toml/under")}) {
        tests::tools::write(sandbox.path("bundle.json"), bundle_with(path));

        EXPECT_EQ(tests::tools::thrown([&sandbox](void) {(void)xdump::sync::import_bundle(sandbox.path("bundle.json"), sandbox.path("copy"));}),
            utils::exception::InternalCode::Parser) << path;
        EXPECT_FALSE(std::filesystem::exists(sandbox.path("copy"))) << path;
    }
}

TEST(ImportBundle, NotABundle) {
    x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("bundle.json"), "{}");

    EXPECT_EQ(tests::tools::thrown([&sandbox](void) {(void)xdump::sync::import_bundle(sandbox.path("bundle.json"), sandbox.path("copy"));}),
        utils::exception::InternalCode::Parser);
}

TEST(ImportBundle, FolderNotEmpty) {
    x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("bundle.json"), bundle_with("files/x"));
    tests::tools::write(sandbox.path("copy") / "kept", "x");

    EXPECT_EQ(tests::tools::thrown([&sandbox](void) {(void)xdump::sync::import_bundle(sandbox.path("bundle.json"), sandbox.path("copy"));}),
        utils::exception::InternalCode::InvalidArgument);
}
