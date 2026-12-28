#include "utils/input_document.h"
#include "utils/error.h"

namespace vanillapdf {
namespace cli {

InputDocument::InputDocument(const std::string& path, const std::string& password) : m_path(path) {
    THROW_IF_NOT_SUCCESS(File_Open(path.c_str(), m_file.out()), "Failed to open file");
    THROW_IF_NOT_SUCCESS(Document_OpenFile(m_file, m_document.out()), "Failed to open document");

    // The file has to be initialized before, which opening the document does
    Unlock(password);
}

const std::string& InputDocument::GetPath() const {
    return m_path;
}

FileHandle* InputDocument::GetFile() const {
    return m_file;
}

DocumentHandle* InputDocument::GetDocument() const {
    return m_document;
}

void InputDocument::Unlock(const std::string& password) {
    boolean_type encrypted = VANILLAPDF_RV_FALSE;
    THROW_IF_NOT_SUCCESS(File_IsEncrypted(m_file, &encrypted), "Failed to determine encryption state");
    if (encrypted != VANILLAPDF_RV_TRUE) {
        return;
    }

    auto result = File_SetEncryptionPassword(m_file, password.c_str());
    if (result == VANILLAPDF_ERROR_INVALID_PASSWORD && password.empty()) {
        throw PdfException(result, "The document is encrypted and needs a password");
    }

    if (result == VANILLAPDF_ERROR_INVALID_PASSWORD) {
        throw PdfException(result, "The password is not correct");
    }

    THROW_IF_NOT_SUCCESS(result, "Failed to unlock document");
}

} // cli
} // vanillapdf
