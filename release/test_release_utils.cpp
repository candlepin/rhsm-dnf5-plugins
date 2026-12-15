#include "release_utils.hpp"

#include <gtest/gtest.h>

#include <optional>
#include <string>

namespace {

// A release that is set must be rendered as a human readable message.
TEST(FormatReleaseOutputTest, HumanReadableReleaseSet) {
    EXPECT_EQ(format_release_output(std::optional<std::string>("9.4"), false), "Current release: 9.4");
    EXPECT_EQ(format_release_output(std::optional<std::string>("10"), false), "Current release: 10");
}

// When no release is set, the human readable output says so.
TEST(FormatReleaseOutputTest, HumanReadableReleaseNotSet) {
    EXPECT_EQ(format_release_output(std::nullopt, false), "Release not set");
    EXPECT_EQ(format_release_output(std::optional<std::string>(), false), "Release not set");
}

// A release that is set must be rendered as a JSON document.
TEST(FormatReleaseOutputTest, JsonReleaseSet) {
    EXPECT_EQ(
            format_release_output(std::optional<std::string>("9.4"), true),
            "{\"current_release\": \"9.4\"}");
}

// When no release is set, the JSON output contains null.
TEST(FormatReleaseOutputTest, JsonReleaseNotSet) {
    EXPECT_EQ(format_release_output(std::nullopt, true), "{\"current_release\": null}");
}

// Special characters in the release must be escaped in the JSON output, but
// must be kept verbatim in the human readable output.
TEST(FormatReleaseOutputTest, JsonEscapesSpecialCharacters) {
    EXPECT_EQ(
            format_release_output(std::optional<std::string>("a\"b\\c"), true),
            "{\"current_release\": \"a\\\"b\\\\c\"}");
    EXPECT_EQ(
            format_release_output(std::optional<std::string>("a\"b"), false), "Current release: a\"b");
}

// json_escape() escapes the characters that cannot appear verbatim in a JSON
// string.
TEST(JsonEscapeTest, EscapesQuotesAndBackslashes) {
    EXPECT_EQ(json_escape(""), "");
    EXPECT_EQ(json_escape("plain"), "plain");
    EXPECT_EQ(json_escape("a\"b"), "a\\\"b");
    EXPECT_EQ(json_escape("a\\b"), "a\\\\b");
}

TEST(JsonEscapeTest, EscapesControlCharacters) {
    EXPECT_EQ(json_escape("a\nb"), "a\\nb");
    EXPECT_EQ(json_escape("a\tb"), "a\\tb");
    EXPECT_EQ(json_escape("a\rb"), "a\\rb");
    EXPECT_EQ(json_escape("a\bb"), "a\\bb");
    EXPECT_EQ(json_escape("a\fb"), "a\\fb");
}

TEST(JsonEscapeTest, EscapesOtherControlCharactersAsUnicode) {
    EXPECT_EQ(json_escape(std::string{'a', '\x01', 'b'}), "a\\u0001b");
    EXPECT_EQ(json_escape(std::string{'a', '\x1f', 'b'}), "a\\u001fb");
}

TEST(JsonEscapeTest, KeepsNonAsciiBytesVerbatim) {
    EXPECT_EQ(json_escape("héllo"), "héllo");
}

// The rhc daemon returns the raw content of the releasever file, which
// conventionally ends with a newline. Surrounding whitespace must be
// stripped, and a value that is empty afterwards means "not set".
TEST(NormalizeReleaseTest, StripsSurroundingWhitespace) {
    EXPECT_EQ(normalize_release(std::optional<std::string>("9.4\n")), std::optional<std::string>("9.4"));
    EXPECT_EQ(normalize_release(std::optional<std::string>("  9.4  ")), std::optional<std::string>("9.4"));
    EXPECT_EQ(normalize_release(std::optional<std::string>("\n\t9.4\r\n")), std::optional<std::string>("9.4"));
}

TEST(NormalizeReleaseTest, KeepsPlainValue) {
    EXPECT_EQ(normalize_release(std::optional<std::string>("9.4")), std::optional<std::string>("9.4"));
    EXPECT_EQ(normalize_release(std::optional<std::string>("10")), std::optional<std::string>("10"));
}

TEST(NormalizeReleaseTest, EmptyValueMeansNotSet) {
    EXPECT_EQ(normalize_release(std::optional<std::string>("")), std::nullopt);
    EXPECT_EQ(normalize_release(std::optional<std::string>("\n")), std::nullopt);
    EXPECT_EQ(normalize_release(std::optional<std::string>("  \t\n")), std::nullopt);
    EXPECT_EQ(normalize_release(std::nullopt), std::nullopt);
    EXPECT_EQ(normalize_release(std::optional<std::string>()), std::nullopt);
}

}  // namespace

int main(int argc, char ** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
