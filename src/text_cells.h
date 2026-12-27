#pragma once
#include <algorithm>
#include <cstddef>
#include <string>

// Keep byte offsets for storage while avoiding positions inside valid UTF-8.
// Invalid bytes remain individually editable and are never discarded.
inline std::size_t text_unit_size(const std::string& text, std::size_t pos) {
    if (pos >= text.size()) return 0;
    const auto lead = static_cast<unsigned char>(text[pos]);
    std::size_t len = lead >= 0xc2 && lead <= 0xdf ? 2 :
                      lead >= 0xe0 && lead <= 0xef ? 3 :
                      lead >= 0xf0 && lead <= 0xf4 ? 4 : 1;
    if (len == 1 || len > text.size() - pos) return 1;
    for (std::size_t i = 1; i < len; ++i)
        if ((static_cast<unsigned char>(text[pos + i]) & 0xc0) != 0x80) return 1;
    const auto second = static_cast<unsigned char>(text[pos + 1]);
    if ((lead == 0xe0 && second < 0xa0) || (lead == 0xed && second >= 0xa0) ||
        (lead == 0xf0 && second < 0x90) || (lead == 0xf4 && second >= 0x90)) return 1;
    return len;
}

inline std::size_t text_previous(const std::string& text, std::size_t pos) {
    pos = std::min(pos, text.size());
    if (!pos) return 0;
    std::size_t start = pos - 1;
    while (start > 0 && pos - start < 4 &&
           (static_cast<unsigned char>(text[start]) & 0xc0) == 0x80) --start;
    return start + text_unit_size(text, start) == pos ? start : pos - 1;
}

inline std::size_t text_boundary(const std::string& text, std::size_t pos) {
    pos = std::min(pos, text.size());
    if (pos == text.size()) return pos;
    std::size_t start = pos;
    while (start > 0 && pos - start < 3 &&
           (static_cast<unsigned char>(text[start]) & 0xc0) == 0x80) --start;
    return start + text_unit_size(text, start) > pos ? start : pos;
}
