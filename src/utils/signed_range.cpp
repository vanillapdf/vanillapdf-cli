#include "utils/signed_range.h"
#include "utils/number_utils.h"

#include <cstddef>
#include <string>

namespace vanillapdf {
namespace cli {

bool are_ranges_valid(const std::vector<SignedRange>& ranges, std::int64_t file_size) {
    if (ranges.empty()) {
        return false;
    }

    std::int64_t previous_end = 0;
    for (const auto& range : ranges) {
        if (range.offset < previous_end || range.offset > file_size || range.length < 0) {
            return false;
        }

        // Compared without adding them up, as the sum could overflow
        if (range.length > file_size - range.offset) {
            return false;
        }

        previous_end = range.offset + range.length;
    }

    return true;
}

bool is_signature_only(std::string_view left_out, std::string_view contents) {
    if (left_out.size() < 2 || left_out.front() != '<' || left_out.back() != '>') {
        return false;
    }

    auto digits = left_out.substr(1, left_out.size() - 2);
    if (digits.size() != contents.size() * 2) {
        return false;
    }

    for (std::size_t i = 0; i < contents.size(); i++) {
        auto byte_digits = digits.substr(i * 2, 2);
        auto value = NumberUtils::ParseHexadecimal(byte_digits);
        auto expected = static_cast<unsigned char>(contents[i]);
        if (!value.has_value() || value.value() != expected) {
            return false;
        }
    }

    return true;
}

SignatureCoverage get_signature_coverage(const std::vector<SignedRange>& ranges, std::int64_t file_size,
    std::string_view left_out, std::string_view contents) {
    if (ranges.size() != 2 || ranges[0].offset != 0 || !is_signature_only(left_out, contents)) {
        return SignatureCoverage::Partial;
    }

    auto end = ranges[1].offset + ranges[1].length;
    return end == file_size ? SignatureCoverage::WholeDocument : SignatureCoverage::EarlierRevision;
}

} // cli
} // vanillapdf
