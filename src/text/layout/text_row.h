#ifndef _VANILLAPDF_CLI_TEXT_ROW_H
#define _VANILLAPDF_CLI_TEXT_ROW_H

#include "text/layout/text_segment.h"

#include <vector>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief Segments next to each other on the page, from left to right.
 */
class TextRow {
public:
    /**
     * @brief Divides segments in any order into rows from top to bottom.
     */
    static std::vector<TextRow> Build(std::vector<TextSegment> segments);

    const std::vector<TextSegment>& GetSegments() const;

    /**
     * @brief The number of lines that would fit between a row and the one below it.
     */
    double CountLinesTo(const TextRow& next) const;

private:
    // The usual distance of two baselines, relative to the font size
    static constexpr double LINE_HEIGHT = 1.2;

    explicit TextRow(const TextSegment& segment);

    bool Contains(const TextSegment& segment) const;
    void Add(const TextSegment& segment);
    void SortSegments();

    double m_baseline = 0;
    double m_size = 0;
    std::vector<TextSegment> m_segments;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_TEXT_ROW_H */
