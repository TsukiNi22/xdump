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
##  @file secrets.cpp

File Description:
##  Unit tests of the secret filters
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/secrets.hpp"
#include "tools/Machine.hpp"
#include <x/testkit/Sandbox.hpp>
#include <gtest/gtest.h>
#include <string>
#include <vector>

// Built at run time: no scanner takes this file for a leak
static std::string fake_token(const std::string& prefix)
{
    return prefix + std::string(36, 'A');
}

// One blocking finding, at this line
static bool blocked(const std::string& content, const std::size_t line = 1)
{
    const std::vector<xdump::safety::Finding> findings = xdump::safety::scan_text(content, "file");

    return findings.size() == 1 && findings.front().blocking && findings.front().line == line;
}

/* ------------------------------- Paths -------------------------------- */

TEST(SecretPath, KeysAndBrowserData) {
    for (const char* path: {".ssh/config", "files/.gnupg/pubring", ".mozilla/firefox/profile", "id_ed25519", "a/server.KEY",
            ".env", ".env.local", ".bash_history", ".config/gh/hosts.yml", ".docker/config.json", ".netrc"})
        EXPECT_FALSE(xdump::safety::secret_path(path).empty()) << path;
}

TEST(SecretPath, OrdinaryFiles) {
    for (const char* path: {".zshrc", ".env.example", "id_ed25519.pub", ".config/git/config", "config.json", "hosts.yml", "keys.md"})
        EXPECT_TRUE(xdump::safety::secret_path(path).empty()) << path;
}

/* ------------------------------- Contents -------------------------------- */

TEST(ScanText, Secrets) {
    EXPECT_TRUE(blocked("-----BEGIN OPENSSH " + std::string("PRIVATE KEY-----\n")));
    EXPECT_TRUE(blocked("export GH=" + fake_token("ghp_") + "\n"));
    EXPECT_TRUE(blocked(fake_token("AKIA")));
    EXPECT_TRUE(blocked("a\nb\nexport API_KEY=\"abc123\"\n", 3));
    EXPECT_TRUE(blocked("password: hunter2"));
    EXPECT_TRUE(blocked("url = https://someone:abc@host.invalid/repo"));
}

TEST(ScanText, NotSecrets) {
    for (const char* content: {"password =", "token=$TOKEN", "secret: true", "%wheel ALL=(ALL) NOPASSWD: ALL", "helper = libsecret",
            "PasswordAuthentication no", "packages = [\"pass\", \"libsecret\"]", "sk-short", "task-runner-of-the-whole-project",
            "url = https://host.invalid/repo", "wg-quick@wg0.service", "git@example.com"})
        EXPECT_TRUE(xdump::safety::scan_text(content, "file").empty()) << content;
}

TEST(ScanText, AddressIsAWarning) {
    const std::vector<xdump::safety::Finding> findings = xdump::safety::scan_text("email = someone@domain.invalid\n", "file");

    ASSERT_EQ(findings.size(), 1u);
    EXPECT_FALSE(findings.front().blocking);
    EXPECT_FALSE(xdump::safety::blocks(findings));
    EXPECT_EQ(xdump::safety::finding_line(findings.front()), "file:1: an e-mail address");
}

TEST(ScanText, BinaryIsNotRead) {
    EXPECT_TRUE(xdump::safety::scan_text(std::string("password=abc\0", 13), "file").empty());
}

/* ------------------------------- Folder -------------------------------- */

TEST(ScanFolder, PathsAndContents) {
    x::testkit::Sandbox sandbox;
    tests::tools::write(sandbox.path("folder") / "files" / ".env", "x");
    tests::tools::write(sandbox.path("folder") / "files" / "rc", "token = abcdef\n");
    tests::tools::write(sandbox.path("folder") / "xdump.toml", "name = \"test\"\n");

    const std::vector<xdump::safety::Finding> findings = xdump::safety::scan_folder(sandbox.path("folder"));

    ASSERT_EQ(findings.size(), 2u);
    EXPECT_EQ(findings[0].file, "files/.env");
    EXPECT_EQ(findings[0].line, 0u);
    EXPECT_EQ(findings[1].file, "files/rc");
    EXPECT_TRUE(xdump::safety::blocks(findings));
}
