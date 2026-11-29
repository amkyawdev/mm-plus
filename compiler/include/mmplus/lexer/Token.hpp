#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <variant>

namespace mmplus {

// Position of a code point in a source buffer.
// `offset` is a 0-based byte offset into the buffer; `line` and `column` are
// 1-based. Columns count Unicode code points (a tab advances to the next
// multiple-of-8 column; see docs/syntax.md).
struct SourceLocation {
    std::size_t offset = 0;
    std::uint32_t line = 1;
    std::uint32_t column = 1;

    friend constexpr bool operator==(const SourceLocation&, const SourceLocation&) = default;
};

enum class TokenKind : std::uint8_t {
    EndOfFile,

    Invalid,  // an undecodable/unsupported character was consumed in place

    Identifier,
    IntegerLiteral,
    FloatLiteral,
    StringLiteral,

    // Keywords (Burmese).
    KwStart,   // စတင်
    KwPrint,   // ၎င်း
    KwReturn,  // ပြန်ပြ

    // Punctuation.
    LeftParen, RightParen,
    LeftBrace, RightBrace,
    LeftBracket, RightBracket,
    Semi, Comma, Colon, Dot, Question,

    // Operators.
    Plus, Minus, Star, Slash, Percent,
    Bang, Tilde,
    Equal, PlusPlus, MinusMinus,
    EqualEqual, BangEqual,
    Less, LessEqual, Greater, GreaterEqual,
    Ampersand, Pipe, Caret,
    AmpersandAmpersand, PipePipe,
    ShiftLeft, ShiftRight,
    PlusEqual, MinusEqual, StarEqual, SlashEqual, PercentEqual,
};

// Human-readable spelling of a token kind, e.g. "KwStart" or "IntegerLiteral".
const char* tokenKindName(TokenKind kind);

// Whether the kind is a reserved keyword.
bool isKeyword(TokenKind kind);

struct Token {
    TokenKind kind = TokenKind::EndOfFile;

    // Raw bytes of the token in the source buffer. Only valid while the source
    // buffer outlives the token.
    std::string_view lexeme;

    SourceLocation begin;  // first code point
    SourceLocation end;    // one code point past the last code point

    // Payload for literals: int64 for IntegerLiteral, double for FloatLiteral,
    // std::string for StringLiteral; monostate otherwise.
    std::variant<std::monostate, std::int64_t, double, std::string> literal;

    bool is(TokenKind k) const { return kind == k; }

    std::int64_t integerValue() const;
    double floatValue() const;
    const std::string* stringValue() const;

    // `KwStart 'စတင်' @1:1` or `IntegerLiteral '၁၂၃' @2:4..2:7`.
    std::string describe() const;
};

}  // namespace mmplus