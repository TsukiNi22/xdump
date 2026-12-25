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
##  @file git.cpp

File Description:
##  Unit tests of the sync with a git repository: git is answered by the fake host
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/secrets.hpp"
#include "xdump/core/sync/git.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <filesystem>
#include <string>
#include <vector>

namespace {

// A folder that looks like a repository, and the git answering for it
struct Repository {
    x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    std::filesystem::path folder = sandbox.path("profile");

    Repository()
    {
        (void)std::filesystem::create_directories(this->folder / ".git");
    };

    inline void answer(const std::string& command, const std::string& output, const int code = 0)
    {
        this->host.answers.push_back({command, {code, output, false, false}});
    };
};

} // namespace

// One entry of `git status --porcelain -z`
static std::string entry_of(const std::string& file)
{
    return "?? " + file + std::string(1, '\0');
}

/* ------------------------------- GitSync -------------------------------- */

TEST(GitSync, WithoutRepository) {
    x::testkit::Sandbox sandbox;
    tests::tools::FakeHost host;
    xdump::sync::GitSync git(host, sandbox.path("profile"));

    EXPECT_FALSE(git.repository());
    EXPECT_TRUE(git.remote().empty());
    EXPECT_TRUE(host.queried.empty());
    EXPECT_EQ(tests::tools::thrown([&git](void) {(void)git.pending();}), utils::exception::InternalCode::InvalidAction);
}

TEST(GitSync, HooksAreOffAndTheRemoteIsAdded) {
    Repository repository;
    repository.answer("remote get-url", "", 2);
    xdump::sync::GitSync git(repository.host, repository.folder);

    git.setRemote("git@example.org:someone/profile.git");

    EXPECT_TRUE(repository.host.looked("core.hooksPath=/dev/null"));
    EXPECT_TRUE(repository.host.looked("remote add origin git@example.org:someone/profile.git"));
    EXPECT_FALSE(repository.host.looked(" init"));
}

TEST(GitSync, OptionIsNotARemote) {
    Repository repository;
    xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_EQ(tests::tools::thrown([&git](void) {git.setRemote("--upload-pack=x");}), utils::exception::InternalCode::InvalidArgument);
    EXPECT_TRUE(repository.host.queried.empty());
}

TEST(GitSync, NothingToCommit) {
    Repository repository;
    xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_FALSE(git.commit("sync").done);
    EXPECT_FALSE(repository.host.looked(" commit "));
}

TEST(GitSync, PendingKeepsTheNewNameOfARename) {
    Repository repository;
    const std::string end(1, '\0');
    repository.answer("status --porcelain", "R  new name" + end + "old name" + end + entry_of("other"));
    xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_EQ(git.pending(), (std::vector<std::string>{"new name", "other"}));
}

TEST(GitSync, RemoteWithoutItsLineEnd) {
    Repository repository;
    repository.answer("remote get-url", "git@example.org:someone/profile.git\n");
    xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_EQ(git.remote(), "git@example.org:someone/profile.git");
}

TEST(GitSync, SecretStopsTheCommit) {
    Repository repository;
    tests::tools::write(repository.folder / "files" / ".env", "A=1\n");
    repository.answer("status --porcelain", entry_of("files/.env"));
    xdump::sync::GitSync git(repository.host, repository.folder);

    const xdump::sync::Committed committed = git.commit("sync");

    EXPECT_FALSE(committed.done);
    EXPECT_TRUE(xdump::safety::blocks(committed.findings));
    EXPECT_FALSE(repository.host.looked("add -A"));
}

TEST(GitSync, CommitsEverything) {
    Repository repository;
    tests::tools::write(repository.folder / "files" / "rc", "one\n");
    repository.answer("status --porcelain", entry_of("files/rc"));
    xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_TRUE(git.commit("sync").done);
    EXPECT_TRUE(repository.host.looked("add -A"));
    EXPECT_TRUE(repository.host.looked("commit -m sync"));
}

TEST(GitSync, SecretInTheHistoryToSend) {
    Repository repository;
    repository.answer("remote get-url", "git@example.org:someone/profile.git\n");
    repository.answer("rev-parse --abbrev-ref", "", 1);
    repository.answer("rev-list", "1\n");
    repository.answer("--name-only", "files/rc\n");
    repository.answer("log -m -p", std::string("+++ b/files/rc\n+pass") + "word = abcdef\n");
    const xdump::sync::GitSync git(repository.host, repository.folder);

    const xdump::sync::Outgoing outgoing = git.outgoing();

    EXPECT_EQ(outgoing.commits, 1u);
    EXPECT_TRUE(xdump::safety::blocks(outgoing.findings));
}

TEST(GitSync, OutgoingWithoutRemote) {
    Repository repository;
    repository.answer("remote get-url", "", 2);
    const xdump::sync::GitSync git(repository.host, repository.folder);

    EXPECT_EQ(tests::tools::thrown([&git](void) {(void)git.outgoing();}), utils::exception::InternalCode::InvalidAction);
}

/* ------------------------------- RemoteVisibility -------------------------------- */

TEST(RemoteVisibility, AskedForGithubOnly) {
    tests::tools::FakeHost host;
    host.answers.push_back({"gh repo view", {0, "{\"visibility\":\"PUBLIC\"}\n", false, false}});

    EXPECT_EQ(xdump::sync::remote_visibility(host, "git@example.org:someone/profile.git"), xdump::sync::Visibility::Unknown);
    EXPECT_TRUE(host.queried.empty());
    EXPECT_EQ(xdump::sync::remote_visibility(host, "https://github.com/someone/profile.git"), xdump::sync::Visibility::Public);
    EXPECT_TRUE(host.looked("gh repo view someone/profile"));
}
