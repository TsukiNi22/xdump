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
##  @file transfer.cpp

File Description:
##  Unit tests of the commands moving a profile
\**************************************************************/
#define _Exception
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/ui/cli/transfer.hpp"
#include "tools/Machine.hpp"
#include "tools/thrown.hpp"
#include <gtest/gtest.h>
#include <sstream>
#include <string>
#include <vector>

namespace {

// The streams of a command, and what it said
struct Output {
    std::istringstream in;
    std::ostringstream out;
    std::ostringstream err;
    xdump::cli::Io io{in, out, err, false};
};

} // namespace

static xdump::cli::Request words_of(const std::vector<std::string>& words)
{
    xdump::cli::Request request;

    request.words = words;
    return request;
}

/* ------------------------------- Export, import -------------------------------- */

TEST(ExportProfile, ThenImport) {
    tests::tools::Machine machine;
    machine.listing({});
    const std::string file = (machine.state() / "bundle.json").string();
    Output terminal;

    EXPECT_EQ(xdump::cli::export_profile(machine.profile(), words_of({file}), terminal.io), OK);
    EXPECT_EQ(xdump::cli::import_profile(words_of({file, machine.home().string()}), terminal.io), OK);

    EXPECT_NE(terminal.out.str().find("trust"), std::string::npos);
    EXPECT_TRUE(std::filesystem::exists(machine.home() / "xdump.toml"));
}

TEST(ImportProfile, Usage) {
    Output terminal;

    EXPECT_EQ(tests::tools::thrown([&terminal](void) {(void)xdump::cli::import_profile(words_of({"one"}), terminal.io);}),
        utils::exception::InternalCode::InvalidArgument);
}

/* ------------------------------- Capture -------------------------------- */

TEST(CaptureMachine, SaysWhatWasTaken) {
    tests::tools::Machine machine;
    machine.host.userInstalled = {"git"};
    const xdump::workspace::System system = machine.system();
    Output terminal;

    EXPECT_EQ(xdump::cli::capture_machine(machine.host, system, words_of({machine.profile().string()}), terminal.io), OK);

    EXPECT_NE(terminal.out.str().find("1 packages"), std::string::npos);
    EXPECT_TRUE(machine.host.ran.empty()); // reads only
}
