#include <gtest/gtest.h>

#include "candilix/updatecheck.h"

using candilix::isNewerVersion;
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
