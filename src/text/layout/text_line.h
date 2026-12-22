#ifndef _VANILLAPDF_CLI_TEXT_LINE_H
#define _VANILLAPDF_CLI_TEXT_LINE_H

#include <string>
#include <string_view>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Collects the text of a line, reducing runs of white space to one space.
 */
class TextLine {
public:
    static bool IsSpace(char32_t code_point);

    void Append(std::u32string_view text);
    void AppendSpace();
    void Clear();

    /**
     * @brief The text without surrounding white space, and with ligatures as letters.
     */
    std::u32string GetText() const;
    std::string GetUTF8Text() const;

private:
    std::u32string m_text;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_LINE_H */
