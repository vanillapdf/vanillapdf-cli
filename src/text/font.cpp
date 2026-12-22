#include "text/font.h"
#include "text/encoding_tables.h"
#include "text/font_metrics.h"
#include "text/font_program.h"
#include "text/glyph_list.h"
#include "text/pdf_object.h"
#include "utils/unicode.h"

#include <algorithm>
#include <cmath>

namespace vanillapdf {
namespace cli {

namespace {

// Widths of all fonts but Type3 are in 1/1000 of the font size
const double GLYPH_UNIT = 0.001;

const double FALLBACK_WIDTH = 0.5;
const std::uint32_t MAXIMUM_CID = 0xFFFF;

// Font descriptor flag of fonts with characters outside the standard Latin set
const int SYMBOLIC_FLAG = 1 << 2;

bool is_private_use(char32_t code_point) {
    return code_point >= 0xE000 && code_point <= 0xF8FF;
}

// Producers write such values for glyphs they do not know the character of
bool is_meaningful(const std::u32string& text) {
    return std::any_of(text.begin(), text.end(), [](char32_t code_point) {
        return code_point != 0 && code_point != REPLACEMENT_CHARACTER && !is_private_use(code_point);
    });
}

std::uint32_t to_cid(double number) {
    auto limited = std::clamp(number, 0.0, static_cast<double>(MAXIMUM_CID));
    return static_cast<std::uint32_t>(limited);
}

// The encoding of a font without an /Encoding, which is built into the font
BaseEncoding built_in_encoding(std::string_view font_name, const std::string& subtype, bool is_symbolic) {
    auto standard_font = find_standard_font(font_name);
    if (standard_font == StandardFont::Symbol) {
        return BaseEncoding::Symbol;
    }

    if (standard_font == StandardFont::ZapfDingbats) {
        return BaseEncoding::ZapfDingbats;
    }

    // The character map of TrueType fonts agrees with ASCII, unlike StandardEncoding
    if (subtype == "TrueType" || is_symbolic) {
        return BaseEncoding::WinAnsi;
    }

    return BaseEncoding::Standard;
}

// The encoding in the embedded font program. TrueType programs have no glyph
// names, and are not read.
std::optional<GlyphNames> read_embedded_encoding(DictionaryObjectHandle* descriptor) {
    auto type1_program = find_object(descriptor, "FontFile");
    auto type1_data = to_stream_data(type1_program);
    if (type1_data.has_value()) {
        return read_type1_encoding(type1_data.value());
    }

    auto cff_program = find_object(descriptor, "FontFile3");
    auto cff_data = to_stream_data(cff_program);
    if (cff_data.has_value()) {
        return read_cff_encoding(cff_data.value());
    }

    return std::nullopt;
}

GlyphNames load_glyph_names(DictionaryObjectHandle* dictionary, DictionaryObjectHandle* descriptor,
    BaseEncoding built_in) {
    auto encoding = find_object(dictionary, "Encoding");
    auto encoding_name = to_name(encoding);
    auto encoding_dictionary = to_dictionary(encoding);
    if (!encoding_name.has_value()) {
        encoding_name = find_name(encoding_dictionary, "BaseEncoding");
    }

    // The names in Symbol and ZapfDingbats never follow a Latin encoding
    bool is_dingbats = built_in == BaseEncoding::Symbol || built_in == BaseEncoding::ZapfDingbats;
    std::optional<BaseEncoding> named;
    if (encoding_name.has_value() && !is_dingbats) {
        named = find_base_encoding(encoding_name.value());
    }

    GlyphNames result;
    auto base = named.value_or(built_in);
    for (std::size_t i = 0; i < result.size(); i++) {
        auto code = static_cast<std::uint8_t>(i);
        result[i] = encoding_glyph_name(base, code);
    }

    if (!named.has_value()) {
        auto embedded = read_embedded_encoding(descriptor);
        result = embedded.value_or(result);
    }

    // A code followed by the names for it and the codes after it
    auto differences = find_array(encoding_dictionary, "Differences");
    auto size = get_array_size(differences);
    double code = 0;

    for (size_type i = 0; i < size; i++) {
        auto item = get_array_item(differences, i);
        auto number = to_number(item);
        if (number.has_value()) {
            code = number.value();
            continue;
        }

        auto name = to_name(item);
        if (name.has_value() && code >= 0 && code < static_cast<double>(result.size())) {
            result[static_cast<std::size_t>(code)] = name.value();
        }

        code += 1;
    }

    return result;
}

} // namespace

TextFont::TextFont(DictionaryObjectHandle* dictionary) {
    auto subtype = find_name(dictionary, "Subtype").value_or("");
    auto base_font = find_name(dictionary, "BaseFont");
    if (!base_font.has_value()) {
        // Type3 fonts have no /BaseFont, and at most an optional /Name
        base_font = find_name(dictionary, "Name");
    }

    auto full_name = base_font.value_or("");
    auto name = strip_subset_tag(full_name);

    // Names are UTF-8 by convention only
    auto printable_name = sanitize_utf8(name);
    m_name = std::make_shared<const std::string>(printable_name);

    auto to_unicode = find_object(dictionary, "ToUnicode");
    auto to_unicode_data = to_stream_data(to_unicode);
    if (to_unicode_data.has_value()) {
        m_to_unicode = CMap::parse(to_unicode_data.value());
    } else {
        m_codes_are_unicode = to_name(to_unicode).has_value();
    }

    m_composite = subtype == "Type0";
    if (m_composite) {
        load_composite(dictionary);
    } else {
        load_simple(dictionary, subtype);
    }
}

void TextFont::load_simple(DictionaryObjectHandle* dictionary, const std::string& subtype) {
    auto descriptor = find_dictionary(dictionary, "FontDescriptor");
    auto flags = find_number(descriptor, "Flags").value_or(0);
    bool is_symbolic = (static_cast<int>(flags) & SYMBOLIC_FLAG) != 0;

    auto built_in = built_in_encoding(*m_name, subtype, is_symbolic);
    auto glyph_names = load_glyph_names(dictionary, descriptor, built_in);

    auto name_set = GlyphNameSet::Standard;
    if (built_in == BaseEncoding::ZapfDingbats) {
        name_set = GlyphNameSet::ZapfDingbats;
    }

    for (std::size_t i = 0; i < glyph_names.size(); i++) {
        m_encoding_text[i] = glyph_name_to_unicode(glyph_names[i], name_set);
    }

    load_simple_widths(dictionary, descriptor, glyph_names);
    if (subtype == "Type3") {
        load_type3_metrics(dictionary);
    }
}

void TextFont::load_simple_widths(DictionaryObjectHandle* dictionary, DictionaryObjectHandle* descriptor,
    const GlyphNames& glyph_names) {
    auto standard_font = find_standard_font(*m_name);
    auto missing_width = find_number(descriptor, "MissingWidth");

    for (std::size_t i = 0; i < m_simple_widths.size(); i++) {
        std::optional<double> width;
        if (standard_font.has_value()) {
            width = standard_glyph_width(standard_font.value(), glyph_names[i]);
        }

        m_simple_widths[i] = width.value_or(missing_width.value_or(FALLBACK_WIDTH / GLYPH_UNIT)) * GLYPH_UNIT;
    }

    auto widths = find_array(dictionary, "Widths");
    auto size = get_array_size(widths);
    auto first_code = find_number(dictionary, "FirstChar").value_or(0);

    for (size_type i = 0; i < size; i++) {
        auto code = first_code + static_cast<double>(i);
        if (code < 0 || code >= static_cast<double>(m_simple_widths.size())) {
            continue;
        }

        auto item = get_array_item(widths, i);
        auto width = to_number(item);
        if (width.has_value()) {
            m_simple_widths[static_cast<std::size_t>(code)] = width.value() * GLYPH_UNIT;
        }
    }
}

// Type3 glyphs are drawn in a coordinate system defined by the font matrix
void TextFont::load_type3_metrics(DictionaryObjectHandle* dictionary) {
    auto matrix = find_array(dictionary, "FontMatrix");
    auto scale_x = std::abs(get_array_number(matrix, 0, GLYPH_UNIT));
    auto scale_y = std::abs(get_array_number(matrix, 3, GLYPH_UNIT));

    for (auto& width : m_simple_widths) {
        width = width / GLYPH_UNIT * scale_x;
    }

    double widest = 0;
    auto widths = find_array(dictionary, "Widths");
    auto size = get_array_size(widths);
    for (size_type i = 0; i < size; i++) {
        widest = std::max(widest, get_array_number(widths, i, 0) * scale_x);
    }

    auto box = find_array(dictionary, "FontBBox");
    auto box_height = std::abs(get_array_number(box, 3, 0) - get_array_number(box, 1, 0)) * scale_y;

    // An all zero box is allowed and means that it is unknown
    if (box_height > 0) {
        m_height = box_height;
    } else if (widest > 0) {
        m_height = widest;
    }
}

void TextFont::load_composite(DictionaryObjectHandle* dictionary) {
    auto encoding = find_object(dictionary, "Encoding");
    auto encoding_name = to_name(encoding);
    auto encoding_data = to_stream_data(encoding);

    if (encoding_data.has_value()) {
        m_encoding = CMap::parse(encoding_data.value());
    } else {
        m_encoding = CMap::predefined(encoding_name.value_or("Identity-H"));
    }

    auto descendants = find_array(dictionary, "DescendantFonts");
    auto descendant_object = get_array_item(descendants, 0);
    auto descendant = to_dictionary(descendant_object);

    load_composite_widths(descendant);
    if (m_encoding.is_vertical()) {
        load_vertical_advances(descendant);
    }
}

// The array consists of "first [w1 w2 ...]" and "first last w" groups
void TextFont::load_composite_widths(DictionaryObjectHandle* descendant) {
    m_default_width = find_number(descendant, "DW").value_or(1000) * GLYPH_UNIT;

    auto widths = find_array(descendant, "W");
    auto size = get_array_size(widths);
    size_type position = 0;

    while (position + 1 < size) {
        auto first = to_cid(get_array_number(widths, position, 0));
        auto second = get_array_item(widths, position + 1);
        auto list = to_array(second);

        if (list) {
            auto list_size = std::min<size_type>(get_array_size(list), MAXIMUM_CID + 1);
            for (size_type i = 0; i < list_size; i++) {
                auto cid = first + static_cast<std::uint32_t>(i);
                m_composite_widths[cid] = get_array_number(list, i, 0) * GLYPH_UNIT;
            }

            position += 2;
            continue;
        }

        auto last = to_cid(to_number(second).value_or(0));
        auto width = get_array_number(widths, position + 2, 0) * GLYPH_UNIT;
        for (auto cid = first; cid <= last; cid++) {
            m_composite_widths[cid] = width;
        }

        position += 3;
    }
}

// Like the widths, with three numbers for each character: the advance and the
// position of the vertical origin, which does not matter for text
void TextFont::load_vertical_advances(DictionaryObjectHandle* descendant) {
    auto defaults = find_array(descendant, "DW2");
    m_default_vertical_advance = get_array_number(defaults, 1, -1000) * GLYPH_UNIT;

    auto entries = find_array(descendant, "W2");
    auto size = get_array_size(entries);
    size_type position = 0;

    while (position + 1 < size) {
        auto first = to_cid(get_array_number(entries, position, 0));
        auto second = get_array_item(entries, position + 1);
        auto list = to_array(second);

        if (list) {
            auto count = std::min<size_type>(get_array_size(list) / 3, MAXIMUM_CID + 1);
            for (size_type i = 0; i < count; i++) {
                auto cid = first + static_cast<std::uint32_t>(i);
                m_vertical_advances[cid] = get_array_number(list, i * 3, 0) * GLYPH_UNIT;
            }

            position += 2;
            continue;
        }

        auto last = to_cid(to_number(second).value_or(0));
        auto advance = get_array_number(entries, position + 2, 0) * GLYPH_UNIT;
        for (auto cid = first; cid <= last; cid++) {
            m_vertical_advances[cid] = advance;
        }

        position += 5;
    }
}

std::vector<FontGlyph> TextFont::decode(std::string_view data) const {
    std::vector<FontGlyph> result;
    std::size_t position = 0;

    while (position < data.size()) {
        if (!m_composite) {
            auto code = static_cast<std::uint8_t>(data[position]);
            auto glyph = decode_simple(code);
            result.push_back(glyph);
            position += 1;
            continue;
        }

        auto code = m_encoding.next_code(data, position);
        auto glyph = decode_composite(code);
        result.push_back(glyph);
    }

    return result;
}

std::shared_ptr<const std::string> TextFont::name() const {
    return m_name;
}

bool TextFont::is_vertical() const {
    return m_composite && m_encoding.is_vertical();
}

double TextFont::height() const {
    return m_height;
}

std::optional<std::u32string> TextFont::find_unicode(std::uint32_t code) const {
    if (m_to_unicode.has_value()) {
        return m_to_unicode->find_unicode(code);
    }

    if (m_codes_are_unicode) {
        return std::u32string(1, static_cast<char32_t>(code));
    }

    return std::nullopt;
}

FontGlyph TextFont::decode_simple(std::uint8_t code) const {
    FontGlyph result;
    result.advance = m_simple_widths[code];
    result.is_word_space = code == 0x20;

    auto unicode = find_unicode(code);
    const auto& encoding_text = m_encoding_text[code];

    if (unicode.has_value() && is_meaningful(unicode.value())) {
        result.text = unicode.value();
    } else if (!encoding_text.empty()) {
        result.text = encoding_text;
    } else {
        result.text = std::u32string(1, REPLACEMENT_CHARACTER);
        result.is_unmapped = true;
    }

    return result;
}

FontGlyph TextFont::decode_composite(const CharacterCode& code) const {
    FontGlyph result;
    result.is_word_space = code.length == 1 && code.value == 0x20;

    auto cid = m_encoding.find_cid(code.value);
    result.advance = m_default_width;
    if (cid.has_value()) {
        auto width = m_composite_widths.find(cid.value());
        if (width != m_composite_widths.end()) {
            result.advance = width->second;
        }
    }

    if (m_encoding.is_vertical()) {
        result.advance = m_default_vertical_advance;
        auto advance = m_vertical_advances.find(cid.value_or(0));
        if (cid.has_value() && advance != m_vertical_advances.end()) {
            result.advance = advance->second;
        }
    }

    auto unicode = find_unicode(code.value);
    if (unicode.has_value() && is_meaningful(unicode.value())) {
        result.text = unicode.value();
    } else if (m_encoding.is_utf16()) {
        result.text = std::u32string(1, static_cast<char32_t>(code.value));
    } else {
        result.text = std::u32string(1, REPLACEMENT_CHARACTER);
        result.is_unmapped = true;
    }

    return result;
}

} // cli
} // vanillapdf
