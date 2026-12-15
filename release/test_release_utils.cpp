// Copyright Contributors to the RHSM DNF5 plugins project.
// SPDX-License-Identifier: GPL-3.0-only

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>

#include "utils.hpp"

namespace fs = std::filesystem;

class ReleaseUtilsTest : public ::testing::Test {
protected:
    fs::path temp_dir;

    void SetUp() override {
        temp_dir = fs::temp_directory_path() / "release_test";
        fs::create_directories(temp_dir);
    }

    void TearDown() override {
        fs::remove_all(temp_dir);
    }
};

// --- trim tests ---

TEST_F(ReleaseUtilsTest, TrimEmpty) {
    EXPECT_EQ(release_utils::trim(""), "");
    EXPECT_EQ(release_utils::trim("   "), "");
    EXPECT_EQ(release_utils::trim("\n\t\r"), "");
}

TEST_F(ReleaseUtilsTest, TrimNoWhitespace) {
    EXPECT_EQ(release_utils::trim("9.4"), "9.4");
}

TEST_F(ReleaseUtilsTest, TrimWithWhitespace) {
    EXPECT_EQ(release_utils::trim("  9.4  \n"), "9.4");
    EXPECT_EQ(release_utils::trim("\t9.4\r\n"), "9.4");
}

// --- get_current_release tests ---

TEST_F(ReleaseUtilsTest, GetCurrentRelease_NonexistentFile) {
    auto result = release_utils::get_current_release(temp_dir / "nonexistent");
    EXPECT_FALSE(result.has_value());
}

TEST_F(ReleaseUtilsTest, GetCurrentRelease_WithContent) {
    auto filepath = temp_dir / "releasever";
    std::ofstream(filepath) << "9.4";
    auto result = release_utils::get_current_release(filepath);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "9.4");
}

TEST_F(ReleaseUtilsTest, GetCurrentRelease_WithWhitespace) {
    auto filepath = temp_dir / "releasever";
    std::ofstream(filepath) << "  9.4  \n";
    auto result = release_utils::get_current_release(filepath);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "9.4");
}

TEST_F(ReleaseUtilsTest, GetCurrentRelease_EmptyFile) {
    auto filepath = temp_dir / "releasever";
    std::ofstream(filepath) << "";
    auto result = release_utils::get_current_release(filepath);
    EXPECT_FALSE(result.has_value());
}

TEST_F(ReleaseUtilsTest, GetCurrentRelease_WhitespaceOnly) {
    auto filepath = temp_dir / "releasever";
    std::ofstream(filepath) << "   \n  ";
    auto result = release_utils::get_current_release(filepath);
    EXPECT_FALSE(result.has_value());
}

TEST_F(ReleaseUtilsTest, GetCurrentRelease_MultilineTrimsFirstLine) {
    auto filepath = temp_dir / "releasever";
    std::ofstream(filepath) << "9.4\nextra line";
    auto result = release_utils::get_current_release(filepath);
    ASSERT_TRUE(result.has_value());
    EXPECT_EQ(*result, "9.4");
}

// --- format_release_output tests ---

TEST_F(ReleaseUtilsTest, FormatReleaseOutput_HumanWithRelease) {
    auto release = std::optional<std::string>("9.4");
    EXPECT_EQ(release_utils::format_release_output(release, false), "Release: 9.4");
}

TEST_F(ReleaseUtilsTest, FormatReleaseOutput_HumanNotSet) {
    std::optional<std::string> release = std::nullopt;
    EXPECT_EQ(release_utils::format_release_output(release, false), "Release not set");
}

TEST_F(ReleaseUtilsTest, FormatReleaseOutput_JsonWithRelease) {
    auto release = std::optional<std::string>("9.4");
    EXPECT_EQ(release_utils::format_release_output(release, true), "{\"release\":\"9.4\"}");
}

TEST_F(ReleaseUtilsTest, FormatReleaseOutput_JsonNotSet) {
    std::optional<std::string> release = std::nullopt;
    EXPECT_EQ(release_utils::format_release_output(release, true), "{\"release\":null}");
}

TEST_F(ReleaseUtilsTest, FormatReleaseOutput_JsonEscaping) {
    auto release = std::optional<std::string>("9.\"4");
    // Should escape quote
    std::string result = release_utils::format_release_output(release, true);
    EXPECT_EQ(result, "{\"release\":\"9.\\\"4\"}");
}

int main(int argc, char ** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
