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
##  @file diff.cpp

File Description:
##  Unit tests of the difference of two texts
\**************************************************************/
#define _Attribute
#include <utils/utils.hpp>
#include "xdump/core/safety/diff.hpp"
#include <gtest/gtest.h>
#include <string>

/* ------------------------------ line_diff ------------------------------ */

TEST(LineDiff, SameTexts) {
    EXPECT_EQ(xdump::safety::line_diff("a\nb\n", "a\nb\n"), "");
}

TEST(LineDiff, OneLineChanged) {
    EXPECT_EQ(xdump::safety::line_diff("1\n2\n3\n4\n5\n6\n7\n", "1\n2\n3\n4\nx\n6\n7\n", 1), "  4\n- 5\n+ x\n  6\n");
}

TEST(LineDiff, TwoPartsFarApart) {
    EXPECT_EQ(xdump::safety::line_diff("1\n2\n3\n4\n5\n6\n7\n8\n9\n", "1\nb\n3\n4\n5\n6\n7\nh\n9\n", 1),
        "  1\n- 2\n+ b\n  3\n...\n  7\n- 8\n+ h\n  9\n");
}

TEST(LineDiff, NewAndEmptied) {
    EXPECT_EQ(xdump::safety::line_diff("", "a\n"), "+ a\n");
    EXPECT_EQ(xdump::safety::line_diff("a\n", ""), "- a\n");
}

TEST(LineDiff, WhatCantBeShown) {
    std::string lines;

    for (int i = 0; i < 2001; ++i)
        lines += "x\n";
    EXPECT_EQ(xdump::safety::line_diff(std::string("a\0b", 3), "a"), "binary files differ");
    EXPECT_EQ(xdump::safety::line_diff(lines, "y\n"), "files differ (too long to show)");
    EXPECT_EQ(xdump::safety::line_diff("a\n", "a"), "only the ends of lines differ");
}
