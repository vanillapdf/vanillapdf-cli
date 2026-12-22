#ifndef _VANILLAPDF_CLI_PAGE_GEOMETRY_H
#define _VANILLAPDF_CLI_PAGE_GEOMETRY_H

#include "text/content/matrix.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <optional>
#include <string>

namespace vanillapdf {
namespace cli {
namespace text {

/**
 * @brief The visible part of a page and its rotation.
 */
class PageGeometry {
public:
    explicit PageGeometry(DictionaryObjectHandle* page);

    /**
     * @brief The size of the page as displayed, with the rotation applied.
     */
    double GetWidth() const;
    double GetHeight() const;

    /**
     * @brief The clockwise rotation: 0, 90, 180 or 270 degrees.
     */
    int GetRotation() const;

    /**
     * @brief From default user space to the page as displayed, with the origin at the top left.
     */
    Matrix GetTransformation() const;

private:
    // US Letter, for documents that do not specify a page size
    static constexpr double DEFAULT_WIDTH = 612;
    static constexpr double DEFAULT_HEIGHT = 792;

    struct Box {
        double left = 0;
        double bottom = 0;
        double right = 0;
        double top = 0;

        bool IsEmpty() const;
    };

    static std::optional<Box> FindBox(DictionaryObjectHandle* page, const std::string& key);

    // The crop box within the media box
    static Box FindVisibleBox(DictionaryObjectHandle* page);

    static int FindRotation(DictionaryObjectHandle* page);

    bool IsSideways() const;

    Box m_box;
    int m_rotation = 0;
};

} // text
} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_PAGE_GEOMETRY_H */
