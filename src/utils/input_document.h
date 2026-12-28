#ifndef _VANILLAPDF_CLI_INPUT_DOCUMENT_H
#define _VANILLAPDF_CLI_INPUT_DOCUMENT_H

#include "utils/handle_guard.h"

#include <vanillapdf/c_vanillapdf_api.h>

#include <string>

namespace vanillapdf {
namespace cli {

/**
 * @brief A document that is opened from a file, and unlocked when it is encrypted.
 */
class InputDocument {
public:
    /**
     * @brief Opens the document, or throws PdfException.
     *
     * The password is not used when the document is not encrypted. It can be empty, as many
     * encrypted documents only restrict what the user can do.
     */
    InputDocument(const std::string& path, const std::string& password);

    const std::string& GetPath() const;
    FileHandle* GetFile() const;
    DocumentHandle* GetDocument() const;

private:
    void Unlock(const std::string& password);

    std::string m_path;
    FileGuard m_file;
    DocumentGuard m_document;
};

} // cli
} // vanillapdf

#endif /* _VANILLAPDF_CLI_INPUT_DOCUMENT_H */
