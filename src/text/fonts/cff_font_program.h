#ifndef _VANILLAPDF_CLI_CFF_FONT_PROGRAM_H
#define _VANILLAPDF_CLI_CFF_FONT_PROGRAM_H

#include "text/fonts/byte_reader.h"
#include "text/fonts/cff_charset.h"
#include "text/fonts/cff_index.h"
#include "text/fonts/cff_top_dictionary.h"
#include "text/fonts/font_program_base.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief An embedded CFF font program, bare or in an OpenType font (/FontFile3).
 */
class CFFFontProgram : public FontProgramBase {
public:
    explicit CFFFontProgram(std::string_view data);

    std::optional<GlyphNames> ReadEncoding() override;

private:
    static constexpr std::size_t OFFSET_STANDARD_ENCODING = 0;

    // Offsets up to this one stand for a predefined encoding, or are within the header
    static constexpr std::size_t LAST_RESERVED_OFFSET = 2;

    // The high bit of the encoding format says that supplements follow
    static constexpr std::size_t FORMAT_MASK = 0x7F;
    static constexpr std::size_t FORMAT_RANGES = 1;
    static constexpr std::size_t FORMAT_SUPPLEMENTS = 0x80;

    // Layout of the OpenType table directory
    static constexpr std::size_t TABLE_COUNT_OFFSET = 4;
    static constexpr std::size_t TABLE_DIRECTORY_OFFSET = 12;
    static constexpr std::size_t TABLE_RECORD_SIZE = 16;
    static constexpr std::size_t TABLE_RECORD_LOCATION = 8;

    // The CFF table of an OpenType font. Other data is returned unchanged.
    static std::string_view FindTable(std::string_view data);

    // Reads the parts every font starts with, returning false when they are malformed
    bool ReadHeader();

    CFFCharset ReadCharset() const;
    std::optional<GlyphNames> ReadEncodingTable() const;
    void ReadCodes(ByteReader& reader, std::size_t format, GlyphNames& result) const;
    void ReadSupplements(ByteReader& reader, GlyphNames& result) const;
    std::string GetString(std::size_t number) const;

    std::string_view m_data;
    CFFTopDictionary m_top_dictionary;
    CFFIndex m_strings;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CFF_FONT_PROGRAM_H */
