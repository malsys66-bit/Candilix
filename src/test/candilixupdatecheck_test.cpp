#include <gtest/gtest.h>

#include "candilix/updatecheck.h"

using candilix::isNewerVersion;
using candilix::listOfFixes;
using candilix::readUpdateList;

TEST(CandilixUpdateCheckTest, VersionsCompareByNumber) {
    EXPECT_TRUE(isNewerVersion("1.1.10", "1.1.9"));
    EXPECT_TRUE(isNewerVersion("2.0", "1.99.9"));
    EXPECT_FALSE(isNewerVersion("1.1.2", "1.1.2"));
    EXPECT_FALSE(isNewerVersion("1.1.0", "1.1"));
    EXPECT_FALSE(isNewerVersion("1.0.9", "1.1.2"));
}

TEST(CandilixUpdateCheckTest, ReadsItsOwnLine) {
    const auto answer = readUpdateList(
            R"({"studio":{"version":"9.9"},"dj":{"version":"1.2.0","new":"More\nskins"}})");
    EXPECT_TRUE(answer.ok);
    EXPECT_EQ("1.2.0", answer.version);
    EXPECT_EQ("More skins", answer.what);
}

TEST(CandilixUpdateCheckTest, RefusesBrokenLists) {
    for (const char* text : {"",
                 "<html>",
                 "[]",
                 "{}",
                 R"({"dj":7})",
                 R"({"dj":{"version":2}})",
                 R"({"dj":{"version":"2"}})",
                 R"({"dj":{"version":"2.x"}})",
                 R"({"dj":{"version":"2.0<b>"}})",
                 R"({"dj":{"version":"2.0\n"}})",
                 R"({"dj":{"version":"1.2.3.4.5"}})"}) {
        EXPECT_FALSE(readUpdateList(text).ok) << text;
    }
}

TEST(CandilixUpdateCheckTest, ListsTheFixesOfEveryNewerVersion) {
    const auto answer = readUpdateList(
            R"({"dj":{"version":"1.1.10","history":[{"version":"1.1.8","fixes":["Eight"]},)"
            R"({"version":"1.1.10","fixes":["Ten\na","",5,"Ten b"]},{"version":"1.1.9","fixes":["Nine"]},)"
            R"({"version":"1.1.11","fixes":["Not out yet"]},{"version":"x","fixes":["Bad"]},7]}})");
    EXPECT_EQ("Fixed in 1.1.10\n- Ten a\n- Ten b\n\nFixed in 1.1.9\n- Nine", listOfFixes(answer, "1.1.8"));
    EXPECT_EQ("Fixed in 1.1.10\n- Ten a\n- Ten b", listOfFixes(answer, "1.1.10"));
    EXPECT_EQ("", listOfFixes(readUpdateList(R"({"dj":{"version":"2.0"}})"), "1.0"));
}
