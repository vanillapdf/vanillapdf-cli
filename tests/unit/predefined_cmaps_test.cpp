#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

#include "text/fonts/predefined_cmaps.h"

using namespace std::string_view_literals;
using namespace vanillapdf::cli::text;

static std::vector<std::uint32_t> split(std::string_view name, std::string_view data) {
    auto cmap = PredefinedCMaps::Create(name);
    std::vector<std::uint32_t> result;
    std::size_t position = 0;
    while (position < data.size()) {
        auto code = cmap.ReadCode(data, position);
        result.push_back(code.value);
    }

    return result;
}

TEST(PredefinedCMaps, KnowsTheWritingMode) {
    EXPECT_TRUE(PredefinedCMaps::Create("V").IsVertical());
    EXPECT_TRUE(PredefinedCMaps::Create("Identity-V").IsVertical());
    EXPECT_FALSE(PredefinedCMaps::Create("Identity-H").IsVertical());
    EXPECT_FALSE(PredefinedCMaps::Create("H").IsVertical());
    EXPECT_FALSE(PredefinedCMaps::Create("").IsVertical());
}

TEST(PredefinedCMaps, MapsIdentity) {
    auto identity = PredefinedCMaps::Create("Identity-H");
    EXPECT_EQ(identity.FindCID(0), 0u);
    EXPECT_EQ(identity.FindCID(0xFFFF), 0xFFFFu);
    EXPECT_EQ(identity.FindCID(0x10000), std::nullopt);
    EXPECT_EQ(PredefinedCMaps::Create("GBK-EUC-H").FindCID(0x41), std::nullopt);
}

TEST(PredefinedCMaps, ReadsUTF16) {
    const std::vector<std::uint32_t> expected = {0x3042, 0x1F600};
    EXPECT_EQ(split("UniJIS-UTF16-H", "\x30\x42\xD8\x3D\xDE\x00"sv), expected);

    // An unpaired surrogate and an odd byte
    const std::vector<std::uint32_t> malformed = {0xFFFD, 0};
    EXPECT_EQ(split("UniJIS-UCS2-H", "\xD8\x3D\x41"sv), malformed);
}

TEST(PredefinedCMaps, SplitsLegacyCharacterSets) {
    EXPECT_EQ(split("90ms-RKSJ-H", "A\xB1\x82\xA0\xE0\x40"sv),
        (std::vector<std::uint32_t>{0x41, 0xB1, 0x82A0, 0xE040}));
    EXPECT_EQ(split("CNS-EUC-H", "A\xA4\xA1\x8E\xA2\xA1\xA1"sv),
        (std::vector<std::uint32_t>{0x41, 0xA4A1, 0x8EA2A1A1}));
    for (auto name : {"GB-EUC-H", "GBK-EUC-H", "ETen-B5-H", "KSCms-UHC-H"}) {
        EXPECT_EQ(split(name, "A\xB0\xA1"sv), (std::vector<std::uint32_t>{0x41, 0xB0A1})) << name;
    }

    EXPECT_EQ(split("Unknown", "A\xB0\xA1"sv), (std::vector<std::uint32_t>{0x41B0, 0xA1}));
}
