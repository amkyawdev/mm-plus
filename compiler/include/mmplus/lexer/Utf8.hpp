#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

// Small, self-contained UTF-8 helpers shared by the lexer and the diagnostic
// renderer. Functions are inline so no extra translation unit is required.
//
// Character model (documented in docs/syntax.md):
//   * Sources must be valid UTF-8; malformed sequences are detected and
//     reported, never guessed at.
//   * Numbers use ASCII digits ('0'-'9') and Myanmar digits (U+1040-U+1049).
//   * Identifiers use ASCII letters, '_', and the full Myanmar block
//     U+1000-U+109F (minus the digit code points U+1040-U+1049 at the start
//     position), plus ASCII/Myanmar digits when continuing. No other scripts
//     are treated as identifier characters in this version.

namespace mmplus {
namespace utf8 {

// Sentinel for a code point that could not be decoded.
constexpr std::uint32_t kInvalid = 0xFFFFFFFFu;

// Reason a byte sequence was rejected, for diagnostics.
enum class Error : std::uint8_t {
    None,
    TruncatedSequence,  // lead byte at the end of the buffer with no continuations
    BadContinuation,    // a continuation byte was expected but not found
    Overlong,           // sequence encodes a code point that needs fewer bytes
    Surrogate,          // encodes a UTF-16 surrogate (U+D800-U+DFFF)
    OutOfRange,         // lead byte 0xF5-0xFF or code point above U+10FFFF
};

// Result of decoding one code point at a byte offset.
struct Decoded {
    std::uint32_t cp = 0;  // code point, or kInvalid when `valid == false`
    std::uint8_t len = 0;  // bytes consumed; 0 signals end of input
    bool valid = true;
    Error error = Error::None;  // meaningful only when `valid == false`
};

// Decode the code point starting at byte `off`. Never reads past the end of the
// buffer. Rejects truncated sequences, bad continuations, overlong encodings,
// UTF-16 surrogates, and code points above U+10FFFF, recording the specific
// reason in `error`. On malformed input `len` is 1 so callers can
// resynchronize.
inline Decoded decodeAt(const char* s, std::size_t n, std::size_t off) {
    if (off >= n) return {};
    const auto b0 = static_cast<unsigned char>(s[off]);

    if (b0 < 0x80) return {b0, 1, true};

    // 0x80-0xBF: stray continuation byte. 0xC0/0xC1: overlong 2-byte lead.
    if (b0 < 0xC2) {
        return {kInvalid, 1, false, b0 < 0xC0 ? Error::BadContinuation : Error::Overlong};
    }

    if (b0 <= 0xDF) {
        if (off + 1 >= n) return {kInvalid, 1, false, Error::TruncatedSequence};
        const auto b1 = static_cast<unsigned char>(s[off + 1]);
        if ((b1 & 0xC0) != 0x80) return {kInvalid, 1, false, Error::BadContinuation};
        return {static_cast<std::uint32_t>(((b0 & 0x1Fu) << 6) | (b1 & 0x3Fu)), 2, true};
    }

    if (b0 <= 0xEF) {
        if (off + 2 >= n) return {kInvalid, 1, false, Error::TruncatedSequence};
        const auto b1 = static_cast<unsigned char>(s[off + 1]);
        const auto b2 = static_cast<unsigned char>(s[off + 2]);
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80)
            return {kInvalid, 1, false, Error::BadContinuation};
        const auto cp =
            static_cast<std::uint32_t>(((b0 & 0x0Fu) << 12) | ((b1 & 0x3Fu) << 6) | (b2 & 0x3Fu));
        if (cp < 0x800) return {kInvalid, 1, false, Error::Overlong};
        if (cp >= 0xD800 && cp <= 0xDFFF) return {kInvalid, 1, false, Error::Surrogate};
        return {cp, 3, true};
    }

    if (b0 <= 0xF4) {
        if (off + 3 >= n) return {kInvalid, 1, false, Error::TruncatedSequence};
        const auto b1 = static_cast<unsigned char>(s[off + 1]);
        const auto b2 = static_cast<unsigned char>(s[off + 2]);
        const auto b3 = static_cast<unsigned char>(s[off + 3]);
        if ((b1 & 0xC0) != 0x80 || (b2 & 0xC0) != 0x80 || (b3 & 0xC0) != 0x80)
            return {kInvalid, 1, false, Error::BadContinuation};
        const auto cp = static_cast<std::uint32_t>(((b0 & 0x07u) << 18) | ((b1 & 0x3Fu) << 12) |
                                                   ((b2 & 0x3Fu) << 6) | (b3 & 0x3Fu));
        if (cp < 0x10000) return {kInvalid, 1, false, Error::Overlong};
        if (cp > 0x10FFFF) return {kInvalid, 1, false, Error::OutOfRange};
        return {cp, 4, true};
    }

    return {kInvalid, 1, false, Error::OutOfRange};  // 0xF5-0xFF: invalid lead byte
}

// True for ASCII '0'-'9' and Myanmar digits U+1040-U+1049.
inline bool isDigit(std::uint32_t cp) {
    return (cp >= U'0' && cp <= U'9') || (cp >= 0x1040 && cp <= 0x1049);
}

// Numeric value of an ASCII or Myanmar digit, or -1 if `cp` is not a digit.
inline int digitValue(std::uint32_t cp) {
    if (cp >= U'0' && cp <= U'9') return static_cast<int>(cp - U'0');
    if (cp >= 0x1040 && cp <= 0x1049) return static_cast<int>(cp - 0x1040);
    return -1;
}

// Code points allowed to begin an identifier.
inline bool isIdentifierStart(std::uint32_t cp) {
    if ((cp >= U'a' && cp <= U'z') || (cp >= U'A' && cp <= U'Z') || cp == U'_') return true;
    // Myanmar block, excluding the digit code points.
    return cp >= 0x1000 && cp <= 0x109F && !(cp >= 0x1040 && cp <= 0x1049);
}

// Code points allowed to continue an identifier (start + digits).
inline bool isIdentifierContinue(std::uint32_t cp) {
    return isIdentifierStart(cp) || isDigit(cp);
}

// Encode one code point as UTF-8. Callers must pass a scalar value.
inline std::string encode(std::uint32_t cp) {
    std::string out;
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
    return out;
}

}  // namespace utf8
}  // namespace mmplus