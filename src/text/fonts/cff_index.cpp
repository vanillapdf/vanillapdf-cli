#include "text/fonts/cff_index.h"

namespace vanillapdf {
namespace cli {
namespace text {

std::optional<CFFIndex> CFFIndex::Read(std::string_view data, std::size_t& position) {
    CFFIndex result;
    ByteReader reader(data, position);
    auto count = reader.Read(2);
    if (reader.HasFailed()) {
        return std::nullopt;
    }

    // An empty index consists of the count only
    if (count == 0) {
        position = reader.GetPosition();
        return result;
    }

    auto offsets = ReadOffsets(reader, count);
    if (offsets.empty()) {
        return std::nullopt;
    }

    // Offsets count from the byte before the items
    auto base = reader.GetPosition() - 1;
    auto items = data.substr(base);
    if (!result.AddItems(items, offsets)) {
        return std::nullopt;
    }

    position = base + offsets.back();
    return result;
}

std::vector<std::size_t> CFFIndex::ReadOffsets(ByteReader& reader, std::size_t count) {
    std::vector<std::size_t> result;
    auto offset_size = reader.Read(1);
    if (offset_size < 1 || offset_size > MAXIMUM_OFFSET_SIZE) {
        return result;
    }

    for (std::size_t i = 0; i <= count && !reader.HasFailed(); i++) {
        auto offset = reader.Read(offset_size);
        result.push_back(offset);
    }

    if (reader.HasFailed()) {
        result.clear();
    }

    return result;
}

bool CFFIndex::AddItems(std::string_view data, const std::vector<std::size_t>& offsets) {
    for (std::size_t i = 0; i + 1 < offsets.size(); i++) {
        auto start = offsets[i];
        auto end = offsets[i + 1];
        if (start < 1 || end < start || end > data.size()) {
            return false;
        }

        auto item = data.substr(start, end - start);
        m_items.push_back(item);
    }

    return true;
}

std::size_t CFFIndex::GetSize() const {
    return m_items.size();
}

std::string_view CFFIndex::GetItem(std::size_t position) const {
    if (m_items.size() <= position) {
        return std::string_view();
    }

    return m_items[position];
}

} // text
} // cli
} // vanillapdf
