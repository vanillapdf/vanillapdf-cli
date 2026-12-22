#include "text/content/page_text_extractor.h"
#include "text/content/content_interpreter.h"
#include "text/content/page_geometry.h"
#include "text/layout/duplicate_glyph_filter.h"
#include "utils/error.h"
#include "utils/object_utils.h"

namespace vanillapdf {
namespace cli {
namespace text {

PageTextExtractor::PageTextExtractor(FileHandle* file) : m_file(file) {
}

PageText PageTextExtractor::Extract(PageObjectHandle* page) {
    DictionaryObjectGuard dictionary;
    THROW_IF_NOT_SUCCESS(PageObject_GetBaseObject(page, dictionary.out()), "Failed to get page dictionary");

    PageText result;
    PageGeometry geometry(dictionary);
    result.width = geometry.GetWidth();
    result.height = geometry.GetHeight();
    result.rotation = geometry.GetRotation();

    auto content = ReadContent(dictionary, result.problems);
    auto resources_object = ObjectUtils::FindInheritedObject(dictionary, "Resources");
    auto resources = ObjectUtils::ToDictionary(resources_object);
    auto transformation = geometry.GetTransformation();

    ContentInterpreter interpreter(m_file, m_font_cache, result);
    interpreter.Run(content, resources, transformation);

    result.glyphs = DuplicateGlyphFilter::Filter(result.glyphs);
    return result;
}

std::string PageTextExtractor::ReadContent(DictionaryObjectHandle* page, std::vector<std::string>& problems) {
    auto contents = ObjectUtils::FindObject(page, "Contents");
    auto streams = ObjectUtils::ToArray(contents);
    if (streams) {
        return JoinStreams(streams, problems);
    }

    auto data = ObjectUtils::ToStreamData(contents);
    if (contents && !data.has_value()) {
        throw PdfException(VANILLAPDF_ERROR_GENERAL, "Failed to read page content");
    }

    return data.value_or("");
}

std::string PageTextExtractor::JoinStreams(ArrayObjectHandle* streams, std::vector<std::string>& problems) {
    std::string result;
    auto size = ObjectUtils::GetArraySize(streams);

    for (size_type i = 0; i < size; i++) {
        auto stream = ObjectUtils::GetArrayItem(streams, i);
        auto data = ObjectUtils::ToStreamData(stream);
        if (!data.has_value()) {
            problems.push_back("Failed to read a content stream");
            continue;
        }

        result += data.value();
        result.push_back('\n');
    }

    return result;
}

} // text
} // cli
} // vanillapdf
