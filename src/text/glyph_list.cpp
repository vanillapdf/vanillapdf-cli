#include "text/glyph_list.h"
#include "text/glyph_list_data.h"

#include <algorithm>
#include <cstddef>

namespace vanillapdf {
namespace cli {

namespace {

struct GlyphReplacement {
    std::string_view name;
    char32_t code_point;
};

// Names the glyph list maps to the private use area, but which have a standard
// code point as well
const GlyphReplacement PRIVATE_USE_REPLACEMENTS[] = {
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

const std::string_view STYLE_SUFFIXES[] = {
    "small", "oldstyle", "superior", "inferior",
};

bool is_private_use(char32_t code_point) {
    return code_point >= 0xE000 && code_point <= 0xF8FF;
}

std::u32string find_glyph(const GlyphListEntry* table, std::size_t size, std::string_view name) {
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

std::u32string find_adobe_glyph(std::string_view name) {
    auto result = find_glyph(ADOBE_GLYPH_LIST, ADOBE_GLYPH_LIST_SIZE, name);
    if (result.size() != 1 || !is_private_use(result[0])) {
        return result;
    }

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
        auto base = find_adobe_glyph(base_name);
        if (!base.empty()) {
            return base;
        }
    }

    return result;
}

// Parse hexadecimal digits, returning false when there is any other character
bool parse_hexadecimal(std::string_view digits, char32_t& result) {
    result = 0;
    for (char digit : digits) {
        char32_t value = 0;
        if (digit >= '0' && digit <= '9') {
            value = static_cast<char32_t>(digit - '0');
        } else if (digit >= 'A' && digit <= 'F') {
            value = static_cast<char32_t>(digit - 'A' + 10);
        } else if (digit >= 'a' && digit <= 'f') {
            value = static_cast<char32_t>(digit - 'a' + 10);
        } else {
            return false;
        }

        result = result * 16 + value;
    }

    return true;
}

bool is_scalar_value(char32_t code_point) {
    return code_point <= 0x10FFFF && (code_point < 0xD800 || code_point > 0xDFFF);
}

// Names of the form uniXXXX, uniXXXXYYYY... and uXXXX to uXXXXXX
std::u32string parse_unicode_name(std::string_view name) {
    std::u32string result;
    char32_t code_point = 0;

    if (name.substr(0, 3) == "uni" && name.size() > 3 && (name.size() - 3) % 4 == 0) {
        for (std::size_t position = 3; position < name.size(); position += 4) {
            auto digits = name.substr(position, 4);
            if (!parse_hexadecimal(digits, code_point) || !is_scalar_value(code_point)) {
                return std::u32string();
            }

            result.push_back(code_point);
        }

        return result;
    }

    if (name.substr(0, 1) == "u" && name.size() >= 5 && name.size() <= 7) {
        auto digits = name.substr(1);
        if (parse_hexadecimal(digits, code_point) && is_scalar_value(code_point)) {
            result.push_back(code_point);
        }
    }

    return result;
}

std::u32string component_to_unicode(std::string_view name, GlyphNameSet name_set) {
    if (name_set == GlyphNameSet::ZapfDingbats) {
        auto dingbat = find_glyph(ZAPF_DINGBATS_GLYPH_LIST, ZAPF_DINGBATS_GLYPH_LIST_SIZE, name);
        if (!dingbat.empty()) {
            return dingbat;
        }
    }

    auto result = find_adobe_glyph(name);
    if (!result.empty()) {
        return result;
    }

    return parse_unicode_name(name);
}

} // namespace

std::u32string glyph_name_to_unicode(std::string_view name, GlyphNameSet name_set) {
    auto base_name = name.substr(0, name.find('.'));
    std::u32string result;

    std::size_t start = 0;
    while (start < base_name.size()) {
        auto end = std::min(base_name.find('_', start), base_name.size());
        auto component = base_name.substr(start, end - start);
        result += component_to_unicode(component, name_set);
        start = end + 1;
    }

    return result;
}

} // cli
} // vanillapdf
