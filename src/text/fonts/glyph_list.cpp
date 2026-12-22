#include "text/fonts/glyph_list.h"
#include "text/extraction_limits.h"
#include "utils/number_utils.h"
#include "utils/unicode_utils.h"

#include <algorithm>

namespace vanillapdf {
namespace cli {
namespace text {

const GlyphList::Replacement GlyphList::PRIVATE_USE_REPLACEMENTS[] = {
    {"registerserif",      0x00AE},
    {"registersans",       0x00AE},
    {"copyrightserif",     0x00A9},
    {"copyrightsans",      0x00A9},
    {"trademarkserif",     0x2122},
    {"trademarksans",      0x2122},
    {"dotlessj",           0x0237},
    {"onefitted",          0x0031},
    {"rupiah",             0x20A8},
    {"threequartersemdash", 0x2014},
    {"radicalex",          0x203E},
    {"arrowvertex",        0x23D0},
    {"arrowhorizex",       0x23AF},
    {"parenlefttp",        0x239B},
    {"parenleftex",        0x239C},
    {"parenleftbt",        0x239D},
    {"parenrighttp",       0x239E},
    {"parenrightex",       0x239F},
    {"parenrightbt",       0x23A0},
    {"bracketlefttp",      0x23A1},
    {"bracketleftex",      0x23A2},
    {"bracketleftbt",      0x23A3},
    {"bracketrighttp",     0x23A4},
    {"bracketrightex",     0x23A5},
    {"bracketrightbt",     0x23A6},
    {"bracelefttp",        0x23A7},
    {"braceleftmid",       0x23A8},
    {"braceleftbt",        0x23A9},
    {"braceex",            0x23AA},
    {"bracerighttp",       0x23AB},
    {"bracerightmid",      0x23AC},
    {"bracerightbt",       0x23AD},
};

std::u32string GlyphList::ToUnicode(std::string_view name, GlyphNameSet name_set) {
    auto base_name = name.substr(0, name.find('.'));
    std::u32string result;

    std::size_t start = 0;
    while (start < base_name.size() && result.size() < ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH) {
        auto end = std::min(base_name.find('_', start), base_name.size());
        auto component = base_name.substr(start, end - start);
        result += ComponentToUnicode(component, name_set);
        start = end + 1;
    }

    return result.substr(0, ExtractionLimits::MAXIMUM_CHARACTER_TEXT_LENGTH);
}

std::u32string GlyphList::ComponentToUnicode(std::string_view name, GlyphNameSet name_set) {
    if (name_set == GlyphNameSet::ZapfDingbats) {
        auto dingbat = FindGlyph(ZAPF_DINGBATS_GLYPH_LIST, ZAPF_DINGBATS_GLYPH_LIST_SIZE, name);
        if (!dingbat.empty()) {
            return dingbat;
        }
    }

    auto result = FindAdobeGlyph(name);
    if (!result.empty()) {
        return result;
    }

    return ParseUnicodeName(name);
}

std::u32string GlyphList::FindGlyph(const GlyphListEntry* table, std::size_t size, std::string_view name) {
    const GlyphListEntry* end = table + size;
    const GlyphListEntry* entry = std::lower_bound(table, end, name,
        [](const GlyphListEntry& candidate, std::string_view value) {
            return std::string_view(candidate.name) < value;
        });

    std::u32string result;
    if (entry == end || name != entry->name) {
        return result;
    }

    for (auto code_point : entry->code_points) {
        if (code_point != 0) {
            result.push_back(code_point);
        }
    }

    return result;
}

std::u32string GlyphList::FindAdobeGlyph(std::string_view name) {
    auto result = FindGlyph(ADOBE_GLYPH_LIST, ADOBE_GLYPH_LIST_SIZE, name);
    if (result.size() != 1 || !UnicodeUtils::IsPrivateUse(result[0])) {
        return result;
    }

    auto replacement = FindReplacement(name);
    return replacement.empty() ? result : replacement;
}

std::u32string GlyphList::FindReplacement(std::string_view name) {
    for (const auto& replacement : PRIVATE_USE_REPLACEMENTS) {
        if (replacement.name == name) {
            return std::u32string(1, replacement.code_point);
        }
    }

    for (auto suffix : STYLE_SUFFIXES) {
        if (name.size() <= suffix.size() || name.substr(name.size() - suffix.size()) != suffix) {
            continue;
        }

        auto base_name = name.substr(0, name.size() - suffix.size());
        auto base = FindAdobeGlyph(base_name);
        if (!base.empty()) {
            return base;
        }
    }

    return std::u32string();
}

std::u32string GlyphList::ParseUnicodeName(std::string_view name) {
    std::u32string result;
    char32_t code_point = 0;

    // One or more characters of four digits each
    if (name.substr(0, 3) == "uni" && name.size() > 3 && (name.size() - 3) % 4 == 0) {
        for (std::size_t position = 3; position < name.size(); position += 4) {
            auto digits = name.substr(position, 4);
            if (!ParseCodePoint(digits, code_point)) {
                return std::u32string();
            }

            result.push_back(code_point);
        }

        return result;
    }

    // A single character of four to six digits
    if (name.substr(0, 1) == "u" && name.size() >= 5 && name.size() <= 7) {
        auto digits = name.substr(1);
        if (ParseCodePoint(digits, code_point)) {
            result.push_back(code_point);
        }
    }

    return result;
}

bool GlyphList::ParseCodePoint(std::string_view digits, char32_t& result) {
    auto number = NumberUtils::ParseHexadecimal(digits);
    if (!number.has_value()) {
        return false;
    }

    result = static_cast<char32_t>(number.value());
    return UnicodeUtils::IsScalarValue(result);
}

} // text
} // cli
} // vanillapdf
