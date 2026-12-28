#include <optional>
#include <string>

#include <gtest/gtest.h>
#include <nlohmann/json.hpp>

#include "utils/json_utils.h"

using vanillapdf::cli::JSONUtils;
using namespace std::string_literals;

TEST(JSONUtils, KeepsTheOrderOfKeys) {
    nlohmann::ordered_json value;
    value["second"] = 2;
    value["first"] = nullptr;
    EXPECT_EQ(JSONUtils::Format(value), "{\n  \"second\": 2,\n  \"first\": null\n}");
    EXPECT_EQ(JSONUtils::FormatCompact(value), "{\"second\":2,\"first\":null}");
}

TEST(JSONUtils, KeepsSpecialCharacters) {
    const auto text = "quote \" backslash \\ controls \b\f\n\r\t\x01\x1f\0 caf\xc3\xa9"s;
    auto formatted = JSONUtils::Format(text);
    auto parsed = nlohmann::json::parse(formatted);
    EXPECT_EQ(parsed.get<std::string>(), text);
}

TEST(JSONUtils, ReplacesInvalidUTF8) {
    const std::string text = "A\xff" "B";
    auto formatted = JSONUtils::Format(text);
    auto formatted_compact = JSONUtils::FormatCompact(text);
    EXPECT_EQ(formatted, "\"A\xef\xbf\xbd" "B\"");
    EXPECT_EQ(formatted_compact, formatted);
}

TEST(JSONUtils, WritesMissingTextAsNull) {
    EXPECT_TRUE(JSONUtils::FromOptional(std::nullopt).is_null());
    EXPECT_EQ(JSONUtils::FromOptional("text"), "text");
    EXPECT_EQ(JSONUtils::FromOptional(""), "");
}
