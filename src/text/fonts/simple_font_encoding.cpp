#include "text/fonts/simple_font_encoding.h"
#include "text/fonts/cff_font_program.h"
#include "text/fonts/font_metrics.h"
#include "text/fonts/type1_font_program.h"
#include "utils/math_utils.h"
#include "utils/object_utils.h"

#include <cstddef>

namespace vanillapdf {
namespace cli {
namespace text {

SimpleFontEncoding::SimpleFontEncoding(DictionaryObjectHandle* dictionary, std::string_view font_name) {
    auto descriptor = ObjectUtils::FindDictionary(dictionary, "FontDescriptor");
    auto encoding = ObjectUtils::FindObject(dictionary, "Encoding");
    auto built_in = FindBuiltInEncoding(dictionary, descriptor, font_name);
    if (built_in == BaseEncoding::ZapfDingbats) {
        m_name_set = GlyphNameSet::ZapfDingbats;
    }

    LoadGlyphNames(encoding, descriptor, built_in);
    ApplyDifferences(encoding);
}

const std::string& SimpleFontEncoding::GetGlyphName(std::uint8_t code) const {
    return m_glyph_names[code];
}

std::u32string SimpleFontEncoding::GetText(std::uint8_t code) const {
    return GlyphList::ToUnicode(m_glyph_names[code], m_name_set);
}

BaseEncoding SimpleFontEncoding::FindBuiltInEncoding(DictionaryObjectHandle* dictionary,
    DictionaryObjectHandle* descriptor, std::string_view font_name) {
    auto standard_font = FontMetrics::FindStandardFont(font_name);
    if (standard_font == StandardFont::Symbol) {
        return BaseEncoding::Symbol;
    }

    if (standard_font == StandardFont::ZapfDingbats) {
        return BaseEncoding::ZapfDingbats;
    }

    auto subtype = ObjectUtils::FindName(dictionary, "Subtype").value_or("");
    auto flags = ObjectUtils::FindNumber(descriptor, "Flags").value_or(0);
    auto flags_converted = MathUtils::SafeTruncate<int>(flags).value_or(0);
    bool is_symbolic = (flags_converted & SYMBOLIC_FLAG) != 0;

    // The character map of TrueType fonts agrees with ASCII, unlike StandardEncoding
    if (subtype == "TrueType" || is_symbolic) {
        return BaseEncoding::WinAnsi;
    }

    return BaseEncoding::Standard;
}

std::optional<GlyphNames> SimpleFontEncoding::ReadEmbeddedEncoding(DictionaryObjectHandle* descriptor) {
    auto type1_object = ObjectUtils::FindObject(descriptor, "FontFile");
    auto type1_data = ObjectUtils::ToStreamData(type1_object);
    if (type1_data.has_value()) {
        Type1FontProgram program(type1_data.value());
        return program.ReadEncoding();
    }

    auto cff_object = ObjectUtils::FindObject(descriptor, "FontFile3");
    auto cff_data = ObjectUtils::ToStreamData(cff_object);
    if (cff_data.has_value()) {
        CFFFontProgram program(cff_data.value());
        return program.ReadEncoding();
    }

    return std::nullopt;
}

void SimpleFontEncoding::LoadGlyphNames(ObjectHandle* encoding, DictionaryObjectHandle* descriptor,
    BaseEncoding built_in) {
    auto encoding_name = ObjectUtils::ToName(encoding);
    if (!encoding_name.has_value()) {
        auto encoding_dictionary = ObjectUtils::ToDictionary(encoding);
        encoding_name = ObjectUtils::FindName(encoding_dictionary, "BaseEncoding");
    }

    // The names in Symbol and ZapfDingbats never follow a Latin encoding
    bool is_dingbats = built_in == BaseEncoding::Symbol || built_in == BaseEncoding::ZapfDingbats;
    std::optional<BaseEncoding> named;
    if (encoding_name.has_value() && !is_dingbats) {
        named = EncodingTables::FindEncoding(encoding_name.value());
    }

    std::optional<GlyphNames> embedded;
    if (!named.has_value()) {
        embedded = ReadEmbeddedEncoding(descriptor);
    }

    if (embedded.has_value()) {
        m_glyph_names = embedded.value();
        return;
    }

    auto base = named.value_or(built_in);
    m_glyph_names = EncodingTables::GetGlyphNames(base);
}

// The array has codes, each followed by the names for it and the codes after it
void SimpleFontEncoding::ApplyDifferences(ObjectHandle* encoding) {
    auto encoding_dictionary = ObjectUtils::ToDictionary(encoding);
    auto differences = ObjectUtils::FindArray(encoding_dictionary, "Differences");
    auto size = ObjectUtils::GetArraySize(differences);
    double code = 0;

    for (size_type i = 0; i < size; i++) {
        auto item = ObjectUtils::GetArrayItem(differences, i);
        auto number = ObjectUtils::ToNumber(item);
        if (number.has_value()) {
            code = number.value();
            continue;
        }

        auto name = ObjectUtils::ToName(item);
        if (name.has_value() && code >= 0 && code < static_cast<double>(m_glyph_names.size())) {
            m_glyph_names[static_cast<std::size_t>(code)] = name.value();
        }

        code += 1;
    }
}

} // text
} // cli
} // vanillapdf
