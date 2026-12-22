#include "text/fonts/predefined_cmaps.h"

namespace vanillapdf {
namespace cli {
namespace text {

CMap PredefinedCMaps::Create(std::string_view name) {
    CMap result;
    result.SetVertical(IsVertical(name));

    // The codes are characters already, so there is nothing to look up
    if (IsUTF16(name)) {
        result.SetUTF16(true);
        return result;
    }

    AddCodespace(name, result.GetCodespace());

    // Every code is its own character identifier
    if (IsIdentity(name)) {
        result.GetCIDMap().AddRange(0x0000, 0xFFFF, 0);
    }

    return result;
}

// Names end with the writing mode, H or V
bool PredefinedCMaps::IsVertical(std::string_view name) {
    if (name == "V") {
        return true;
    }

    return name.size() >= 2 && name.substr(name.size() - 2) == "-V";
}

// Such as UniJIS-UTF16-H. UCS-2 is the part of UTF-16 without surrogates.
bool PredefinedCMaps::IsUTF16(std::string_view name) {
    return Contains(name, "UCS2") || Contains(name, "UTF16");
}

bool PredefinedCMaps::IsIdentity(std::string_view name) {
    return name == "Identity-H" || name == "Identity-V";
}

// Such as 90ms-RKSJ-H
bool PredefinedCMaps::IsShiftJIS(std::string_view name) {
    return Contains(name, "RKSJ");
}

bool PredefinedCMaps::IsTraditionalChineseEUC(std::string_view name) {
    return Contains(name, "CNS-EUC");
}

// Such as GB-EUC-H, GBK-EUC-H, ETen-B5-H and KSCms-UHC-H
bool PredefinedCMaps::IsMixedWidth(std::string_view name) {
    return Contains(name, "EUC") || Contains(name, "GBK") || Contains(name, "B5") || Contains(name, "UHC");
}

void PredefinedCMaps::AddCodespace(std::string_view name, Codespace& codespace) {
    // CNS-EUC would match the mixed width names as well, and has to be tested first
    if (IsShiftJIS(name)) {
        AddShiftJISCodespace(codespace);
    } else if (IsTraditionalChineseEUC(name)) {
        AddTraditionalChineseEUCCodespace(codespace);
    } else if (IsMixedWidth(name)) {
        AddMixedWidthCodespace(codespace);
    } else {
        AddTwoByteCodespace(codespace);
    }
}

void PredefinedCMaps::AddShiftJISCodespace(Codespace& codespace) {
    // ASCII, half width katakana and a few vendor characters
    AddRange(codespace, 1, 0x00, 0x80);
    AddRange(codespace, 1, 0xA0, 0xDF);
    AddRange(codespace, 1, 0xFD, 0xFF);

    // Kanji, on both sides of the katakana
    AddRange(codespace, 2, 0x8140, 0x9FFC);
    AddRange(codespace, 2, 0xE040, 0xFCFC);
}

void PredefinedCMaps::AddTraditionalChineseEUCCodespace(Codespace& codespace) {
    AddRange(codespace, 1, 0x00, 0x80);
    AddRange(codespace, 2, 0xA1A1, 0xFEFE);

    // The further planes of the character set, selected by the second byte
    AddRange(codespace, 4, 0x8EA1A1A1, 0x8EA7FEFE);
}

void PredefinedCMaps::AddMixedWidthCodespace(Codespace& codespace) {
    AddRange(codespace, 1, 0x00, 0x80);
    AddRange(codespace, 2, 0x8140, 0xFEFE);
}

void PredefinedCMaps::AddTwoByteCodespace(Codespace& codespace) {
    AddRange(codespace, 2, 0x0000, 0xFFFF);
}

void PredefinedCMaps::AddRange(Codespace& codespace, std::size_t length, std::uint32_t low, std::uint32_t high) {
    CharacterCode low_code;
    low_code.value = low;
    low_code.length = length;

    CharacterCode high_code;
    high_code.value = high;
    high_code.length = length;

    codespace.AddRange(low_code, high_code);
}

bool PredefinedCMaps::Contains(std::string_view text, std::string_view value) {
    return text.find(value) != std::string_view::npos;
}

} // text
} // cli
} // vanillapdf
