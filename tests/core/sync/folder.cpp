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
##  @file folder.cpp

File Description:
##  Unit tests of the sync with a folder
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/sync/folder.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>

namespace {

// A profile, the folder it is synced with and the state of xdump
struct Sides {
    x::testkit::Sandbox sandbox;
    xdump::sync::FolderPair pair{sandbox.path("profile"), sandbox.path("remote"), sandbox.path("state")};

    Sides()
    {
        tests::tools::write(this->pair.local / "xdump.toml", "name = \"test\"\nmodules = []\n");
        tests::tools::write(this->pair.local / "files" / "rc", "one\n");
    };
};

} // namespace

static xdump::sync::FolderReview review_of(const Sides& sides, const xdump::sync::Direction direction,
    const xdump::sync::Keep keep = xdump::sync::Keep::Neither)
{
    return xdump::sync::review_folder(sides.pair, direction, keep);
}

static std::size_t push(const Sides& sides)
{
    return xdump::sync::apply_folder(sides.pair, review_of(sides, xdump::sync::Direction::Push));
}

/* ------------------------------- Review and apply -------------------------------- */

TEST(ApplyFolder, FirstPushThenNothingLeft) {
    const Sides sides;

    EXPECT_EQ(push(sides), 2u);
    EXPECT_EQ(tests::tools::read(sides.pair.remote / "files" / "rc"), "one\n");
    EXPECT_TRUE(review_of(sides, xdump::sync::Direction::Push).changes.empty());
    EXPECT_TRUE(review_of(sides, xdump::sync::Direction::Pull).changes.empty());
}

TEST(ReviewFolder, NothingWrittenByALook) {
    const Sides sides;

    EXPECT_EQ(review_of(sides, xdump::sync::Direction::Push).changes.size(), 2u);
    EXPECT_FALSE(std::filesystem::exists(sides.pair.remote));
}

TEST(ReviewFolder, ChangeOfTheOtherSideWaits) {
    const Sides sides;
    (void)push(sides);
    tests::tools::write(sides.pair.remote / "files" / "rc", "two\n");

    const xdump::sync::FolderReview pushed = review_of(sides, xdump::sync::Direction::Push);
    EXPECT_TRUE(pushed.changes.empty());
    EXPECT_EQ(pushed.waiting, 1u);

    EXPECT_EQ(xdump::sync::apply_folder(sides.pair, review_of(sides, xdump::sync::Direction::Pull)), 1u);
    EXPECT_EQ(tests::tools::read(sides.pair.local / "files" / "rc"), "two\n");
}

TEST(ReviewFolder, ChangedOnBothSidesIsAConflict) {
    const Sides sides;
    (void)push(sides);
    tests::tools::write(sides.pair.local / "files" / "rc", "here\n");
    tests::tools::write(sides.pair.remote / "files" / "rc", "there\n");

    const xdump::sync::FolderReview review = review_of(sides, xdump::sync::Direction::Push);

    EXPECT_EQ(review.conflicts.size(), 1u);
    EXPECT_EQ(tests::tools::thrown([&sides, &review](void) {(void)xdump::sync::apply_folder(sides.pair, review);}),
        utils::exception::InternalCode::InvalidAction);
    EXPECT_EQ(tests::tools::read(sides.pair.remote / "files" / "rc"), "there\n");
    EXPECT_EQ(review_of(sides, xdump::sync::Direction::Push, xdump::sync::Keep::Local).changes.size(), 1u);
}

TEST(ReviewFolder, KeptSideIsBroughtByTheOtherDirection) {
    const Sides sides;
    (void)push(sides);
    tests::tools::write(sides.pair.local / "files" / "rc", "here\n");
    tests::tools::write(sides.pair.remote / "files" / "rc", "there\n");

    const xdump::sync::FolderReview review = review_of(sides, xdump::sync::Direction::Push, xdump::sync::Keep::Remote);
    EXPECT_EQ(review.kept.size(), 1u);
    EXPECT_TRUE(review.changes.empty());

    (void)xdump::sync::apply_folder(sides.pair, review);
    (void)xdump::sync::apply_folder(sides.pair, review_of(sides, xdump::sync::Direction::Pull));
    EXPECT_EQ(tests::tools::read(sides.pair.local / "files" / "rc"), "there\n");
}

TEST(ApplyFolder, RemovalFollowsAndTheOldFileIsKept) {
    const Sides sides;
    (void)push(sides);
    (void)std::filesystem::remove(sides.pair.local / "files" / "rc");

    EXPECT_EQ(push(sides), 1u);
    EXPECT_FALSE(std::filesystem::exists(sides.pair.remote / "files"));
    EXPECT_EQ(tests::tools::read(sides.pair.state / "sync" / "replaced" / "files" / "rc"), "one\n");
}

TEST(ReviewFolder, SecretsAndLinksStayHere) {
    const Sides sides;
    tests::tools::write(sides.pair.local / "files" / ".env", "A=1\n");
    tests::tools::write(sides.pair.local / "files" / "keys", std::string("pass") + "word = abcdef\n");
    std::filesystem::create_symlink("rc", sides.pair.local / "files" / "link");

    const xdump::sync::FolderReview review = review_of(sides, xdump::sync::Direction::Push);

    EXPECT_EQ(review.changes.size(), 2u);
    EXPECT_EQ(review.findings.size(), 3u);
}

TEST(ReviewFolder, OtherFoldersRefused) {
    const Sides sides;
    const xdump::sync::FolderPair inside{sides.pair.local, sides.pair.local / "copy", sides.pair.state};

    EXPECT_EQ(tests::tools::thrown([&inside](void) {(void)xdump::sync::review_folder(inside, xdump::sync::Direction::Push);}),
        utils::exception::InternalCode::InvalidArgument);
    EXPECT_EQ(tests::tools::thrown([&sides](void) {(void)review_of(sides, xdump::sync::Direction::Pull);}),
        utils::exception::InternalCode::InvalidArgument);

    tests::tools::write(sides.pair.remote / "something", "x");
    EXPECT_EQ(tests::tools::thrown([&sides](void) {(void)review_of(sides, xdump::sync::Direction::Push);}),
        utils::exception::InternalCode::InvalidArgument);
}
