#include "text/fonts/cff_font_program.h"
#include "text/fonts/cff_strings_data.h"
#include "utils/math_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

CFFFontProgram::CFFFontProgram(std::string_view data) : m_data(FindTable(data)) {
}

std::optional<GlyphNames> CFFFontProgram::ReadEncoding() {
    if (!ReadHeader() || m_top_dictionary.IsCIDFont()) {
        return std::nullopt;
    }

    auto offset = m_top_dictionary.GetEncodingOffset();
    if (offset == OFFSET_STANDARD_ENCODING) {
        return EncodingTables::GetGlyphNames(BaseEncoding::Standard);
    }

    if (offset <= LAST_RESERVED_OFFSET || m_top_dictionary.GetCharstringsOffset() == 0) {
        return std::nullopt;
    }

    return ReadEncodingTable();
}

std::string_view CFFFontProgram::FindTable(std::string_view data) {
    if (data.substr(0, 4) != "OTTO") {
        return data;
    }

    ByteReader reader(data, TABLE_COUNT_OFFSET);
    auto table_count = reader.Read(2);
    if (reader.HasFailed() || data.size() <= TABLE_DIRECTORY_OFFSET) {
        return std::string_view();
    }

    auto directory = data.substr(TABLE_DIRECTORY_OFFSET);
    for (std::size_t i = 0; i < table_count; i++) {
        auto record_offset = MathUtils::SafeMultiply<std::size_t>(i, TABLE_RECORD_SIZE);
        if (!record_offset.has_value() || directory.size() <= record_offset.value()) {
            break;
        }

        // A record that is cut off is not a valid one
        auto record = directory.substr(record_offset.value(), TABLE_RECORD_SIZE);
        if (record.size() < TABLE_RECORD_SIZE) {
            break;
        }

        if (record.substr(0, 4) != "CFF ") {
            continue;
        }

        ByteReader record_reader(record, TABLE_RECORD_LOCATION);
        auto offset = record_reader.Read(4);
        auto length = record_reader.Read(4);
        return offset < data.size() ? data.substr(offset, length) : std::string_view();
    }

    return std::string_view();
}

// The header is followed by the names, top dictionaries and strings
bool CFFFontProgram::ReadHeader() {
    ByteReader reader(m_data, 2);
    auto position = reader.Read(1);
    if (reader.HasFailed()) {
        return false;
    }

    auto names = CFFIndex::Read(m_data, position);
    if (!names.has_value()) {
        return false;
    }

    auto top_dictionaries = CFFIndex::Read(m_data, position);
    if (!top_dictionaries.has_value() || top_dictionaries->GetSize() == 0) {
        return false;
    }

    auto strings = CFFIndex::Read(m_data, position);
    if (!strings.has_value()) {
        return false;
    }

    auto top_dictionary_data = top_dictionaries->GetItem(0);
    m_top_dictionary = CFFTopDictionary(top_dictionary_data);
    m_strings = strings.value();
    return true;
}

CFFCharset CFFFontProgram::ReadCharset() const {
    // The charstrings are an index of one item for each glyph
    ByteReader reader(m_data, m_top_dictionary.GetCharstringsOffset());
    auto glyph_count = reader.Read(2);
    return CFFCharset(m_data, m_top_dictionary.GetCharsetOffset(), glyph_count);
}

std::optional<GlyphNames> CFFFontProgram::ReadEncodingTable() const {
    GlyphNames result;
    ByteReader reader(m_data, m_top_dictionary.GetEncodingOffset());
    auto format = reader.Read(1);

    ReadCodes(reader, format & FORMAT_MASK, result);
    if ((format & FORMAT_SUPPLEMENTS) != 0) {
        ReadSupplements(reader, result);
    }

    if (reader.HasFailed()) {
        return std::nullopt;
    }

    return result;
}

// The codes of all glyphs in order, as a list of codes or of code ranges
void CFFFontProgram::ReadCodes(ByteReader& reader, std::size_t format, GlyphNames& result) const {
    auto charset = ReadCharset();
    auto count = reader.Read(1);
    std::size_t glyph = 1;

    for (std::size_t i = 0; i < count && !reader.HasFailed(); i++) {
        auto code = reader.Read(1);
        auto last_code = code;
        if (format == FORMAT_RANGES) {
            last_code += reader.Read(1);
        }

        for (; code <= last_code; code++) {
            auto string_number = charset.GetStringNumber(glyph);
            if (string_number.has_value() && code < result.size()) {
                result[code] = GetString(string_number.value());
            }

            glyph += 1;
        }
    }
}

// Further codes for glyphs that have one already
void CFFFontProgram::ReadSupplements(ByteReader& reader, GlyphNames& result) const {
    auto count = reader.Read(1);
    for (std::size_t i = 0; i < count && !reader.HasFailed(); i++) {
        auto code = reader.Read(1);
        auto string_number = reader.Read(2);
        result[code] = GetString(string_number);
    }
}

std::string CFFFontProgram::GetString(std::size_t number) const {
    if (number < CFF_STANDARD_STRING_COUNT) {
        return std::string(CFF_STANDARD_STRINGS[number]);
    }

    auto item = m_strings.GetItem(number - CFF_STANDARD_STRING_COUNT);
    return std::string(item);
}

} // text
} // cli
} // vanillapdf
