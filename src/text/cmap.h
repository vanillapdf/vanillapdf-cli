#ifndef _VANILLAPDF_CLI_CMAP_H
#define _VANILLAPDF_CLI_CMAP_H

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace vanillapdf {
namespace cli {

// A character code read from a shown string
struct CharacterCode {
    std::uint32_t value = 0;
    std::size_t length = 1;
};

// A character map: either the /ToUnicode map of a font (codes to Unicode) or
// the /Encoding of a composite font (codes to character identifiers).
//
// Malformed input never throws: whatever cannot be understood is skipped.
class CMap {
public:
    // Parse the data of a CMap stream
    static CMap parse(std::string_view data);

    // One of the predefined CMaps of ISO 32000 9.7.5.2. Codes can be split for all
    // of them. Only the Identity ones map codes to character identifiers.
    static CMap predefined(std::string_view name);

    // Read the code at position and advance position past it. At least one byte
    // must be available. Bytes outside the codespace are skipped as one code.
    CharacterCode next_code(std::string_view data, std::size_t& position) const;

    std::optional<std::u32string> find_unicode(std::uint32_t code) const;
    std::optional<std::uint32_t> find_cid(std::uint32_t code) const;

    // The string shown is itself UTF-16BE (the predefined Uni*-UCS2 and -UTF16 CMaps)
    bool is_utf16() const;

    bool is_vertical() const;

private:
    struct CodespaceRange {
        std::size_t length;
        std::uint32_t low;
        std::uint32_t high;
    };

    struct UnicodeRange {
        std::uint32_t low;
        std::uint32_t high;
        std::u32string first;
    };

    struct CidRange {
        std::uint32_t low;
        std::uint32_t high;
        std::uint32_t first;
    };

    friend class CMapParser;

    bool is_in_codespace(std::uint32_t value, std::size_t length) const;
    void sort_ranges();

    std::vector<CodespaceRange> m_codespace;
    std::unordered_map<std::uint32_t, std::u32string> m_unicode_characters;
    std::vector<UnicodeRange> m_unicode_ranges;
    std::unordered_map<std::uint32_t, std::uint32_t> m_cid_characters;
    std::vector<CidRange> m_cid_ranges;
    bool m_utf16 = false;
    bool m_vertical = false;
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_CMAP_H */
