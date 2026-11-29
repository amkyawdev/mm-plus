#include "mmplus/lexer/Lexer.hpp"

#include <charconv>
#include <cstring>
#include <sstream>
#include <system_error>

namespace mmplus {
namespace {

constexpr std::uint32_t kTabStop = 8;

// Reserved words as exact UTF-8 byte sequences (hex escapes keep the bytes
// independent of the toolchain's execution charset).
struct Keyword {
    const char* bytes;
    std::size_t len;
    TokenKind kind;
};

constexpr Keyword kKeywords[] = {
    {"\xE1\x80\x85\xE1\x80\x90\xE1\x80\x84\xE1\x80\xBA", 12, TokenKind::KwStart},   // စတင်
    {"\xE1\x81\x8E\xE1\x80\x84\xE1\x80\xBA\xE1\x80\xB8", 12, TokenKind::KwPrint},   // ၎င်း
    {"\xE1\x80\x95\xE1\x80\xBC\xE1\x80\x94\xE1\x80\xBA\xE1\x80\x95\xE1\x80\xBC", 18,
     TokenKind::KwReturn},  // ပြန်ပြ
};

TokenKind keywordFor(std::string_view lexeme) {
    for (const Keyword& kw : kKeywords) {
        if (lexeme.size() == kw.len && std::memcmp(lexeme.data(), kw.bytes, kw.len) == 0)
            return kw.kind;
    }
    return TokenKind::Identifier;
}

bool isWhitespace(std::uint32_t cp) {
    switch (cp) {
        case U' ':
        case U'\t':
        case U'\n':
        case U'\r':
        case U'\v':
        case U'\f':
            return true;
        default:
            return false;
    }
}

int hexValue(std::uint32_t cp) {
    if (cp >= U'0' && cp <= U'9') return static_cast<int>(cp - U'0');
    if (cp >= U'a' && cp <= U'f') return static_cast<int>(cp - U'a') + 10;
    if (cp >= U'A' && cp <= U'F') return static_cast<int>(cp - U'A') + 10;
    return -1;
}

// Human-readable description of a rejected UTF-8 sequence.
const char* invalidUtf8Reason(utf8::Error error) {
    switch (error) {
        case utf8::Error::TruncatedSequence:
            return "truncated UTF-8 sequence (expected continuation bytes at end of input)";
        case utf8::Error::BadContinuation:
            return "invalid byte in UTF-8 sequence (continuation byte expected)";
        case utf8::Error::Overlong:
            return "overlong UTF-8 encoding is not allowed";
        case utf8::Error::Surrogate:
            return "UTF-8 encoding of a surrogate code point (U+D800-U+DFFF) is not allowed";
        case utf8::Error::OutOfRange:
            return "UTF-8 code point is out of range (must be <= U+10FFFF)";
        case utf8::Error::None:
            break;
    }
    return "invalid UTF-8 byte sequence";
}

}  // namespace

const char* tokenKindName(TokenKind kind) {
    switch (kind) {
        case TokenKind::EndOfFile: return "EndOfFile";
        case TokenKind::Invalid: return "Invalid";
        case TokenKind::Identifier: return "Identifier";
        case TokenKind::IntegerLiteral: return "IntegerLiteral";
        case TokenKind::FloatLiteral: return "FloatLiteral";
        case TokenKind::StringLiteral: return "StringLiteral";
        case TokenKind::KwStart: return "KwStart";
        case TokenKind::KwPrint: return "KwPrint";
        case TokenKind::KwReturn: return "KwReturn";
        case TokenKind::LeftParen: return "LeftParen";
        case TokenKind::RightParen: return "RightParen";
        case TokenKind::LeftBrace: return "LeftBrace";
        case TokenKind::RightBrace: return "RightBrace";
        case TokenKind::LeftBracket: return "LeftBracket";
        case TokenKind::RightBracket: return "RightBracket";
        case TokenKind::Semi: return "Semi";
        case TokenKind::Comma: return "Comma";
        case TokenKind::Colon: return "Colon";
        case TokenKind::Dot: return "Dot";
        case TokenKind::Question: return "Question";
        case TokenKind::Plus: return "Plus";
        case TokenKind::Minus: return "Minus";
        case TokenKind::Star: return "Star";
        case TokenKind::Slash: return "Slash";
        case TokenKind::Percent: return "Percent";
        case TokenKind::Bang: return "Bang";
        case TokenKind::Tilde: return "Tilde";
        case TokenKind::Equal: return "Equal";
        case TokenKind::PlusPlus: return "PlusPlus";
        case TokenKind::MinusMinus: return "MinusMinus";
        case TokenKind::EqualEqual: return "EqualEqual";
        case TokenKind::BangEqual: return "BangEqual";
        case TokenKind::Less: return "Less";
        case TokenKind::LessEqual: return "LessEqual";
        case TokenKind::Greater: return "Greater";
        case TokenKind::GreaterEqual: return "GreaterEqual";
        case TokenKind::Ampersand: return "Ampersand";
        case TokenKind::Pipe: return "Pipe";
        case TokenKind::Caret: return "Caret";
        case TokenKind::AmpersandAmpersand: return "AmpersandAmpersand";
        case TokenKind::PipePipe: return "PipePipe";
        case TokenKind::ShiftLeft: return "ShiftLeft";
        case TokenKind::ShiftRight: return "ShiftRight";
        case TokenKind::PlusEqual: return "PlusEqual";
        case TokenKind::MinusEqual: return "MinusEqual";
        case TokenKind::StarEqual: return "StarEqual";
        case TokenKind::SlashEqual: return "SlashEqual";
        case TokenKind::PercentEqual: return "PercentEqual";
    }
    return "Unknown";
}

bool isKeyword(TokenKind kind) {
    switch (kind) {
        case TokenKind::KwStart:
        case TokenKind::KwPrint:
        case TokenKind::KwReturn:
            return true;
        default:
            return false;
    }
}

std::int64_t Token::integerValue() const {
    const auto* v = std::get_if<std::int64_t>(&literal);
    return v ? *v : 0;
}

double Token::floatValue() const {
    const auto* v = std::get_if<double>(&literal);
    return v ? *v : 0.0;
}

const std::string* Token::stringValue() const {
    return std::get_if<std::string>(&literal);
}

std::string Token::describe() const {
    std::ostringstream os;
    os << tokenKindName(kind) << " '" << std::string(lexeme) << "' @" << begin.line << ':'
       << begin.column;
    if (end.line != begin.line || end.column != begin.column)
        os << ".." << end.line << ':' << end.column;
    return os.str();
}

// ------------------------------------------------------------------ Lexer --

utf8::Decoded Lexer::peek(std::size_t ahead) const {
    return utf8::decodeAt(source_.data(), source_.size(), offset_ + ahead);
}

bool Lexer::consume(utf8::Decoded d) {
    offset_ += d.len;
    if (d.cp == U'\n') {
        ++line_;
        column_ = 1;
    } else if (d.cp == U'\t') {
        column_ += kTabStop - ((column_ - 1) % kTabStop);
    } else {
        ++column_;
    }
    return true;
}

void Lexer::report(Severity severity, SourceLocation at, std::string message, std::size_t length,
                   std::string code) {
    diags_.report(severity, at, std::move(message), length, std::move(code));
}

void Lexer::reportInvalidUtf8(const utf8::Decoded& d, SourceLocation at) {
    report(Severity::Error, at, invalidUtf8Reason(d.error), 1, "MM-LEX-0010");
}

void Lexer::skipTrivia() {
    for (;;) {
        const auto d = peek();
        if (d.len == 0) return;
        if (!d.valid) {  // malformed UTF-8 between tokens
            reportInvalidUtf8(d, location());
            consume(d);
            continue;
        }
        if (isWhitespace(d.cp)) {
            consume(d);
            continue;
        }
        if (d.cp == U'/' && offset_ + 1 < source_.size()) {
            const unsigned char nx = static_cast<unsigned char>(source_[offset_ + 1]);
            if (nx == '/') {  // line comment
                consume(d);
                consume(peek());
                for (;;) {
                    const auto c = peek();
                    if (c.len == 0 || c.cp == U'\n') break;
                    if (!c.valid) {
                        reportInvalidUtf8(c, location());
                        consume(c);
                        continue;
                    }
                    consume(c);
                }
                continue;
            }
            if (nx == '*') {  // block comment (nesting allowed)
                const SourceLocation at = location();
                consume(d);
                consume(peek());
                std::uint32_t depth = 1;
                while (depth > 0) {
                    const auto c = peek();
                    if (c.len == 0) {
                        report(Severity::Error, at, "unterminated block comment", 0,
                               "MM-LEX-0001");
                        return;
                    }
                    if (!c.valid) {
                        reportInvalidUtf8(c, location());
                        consume(c);
                        continue;
                    }
                    if (c.cp == U'/' && offset_ + 1 < source_.size() &&
                        static_cast<unsigned char>(source_[offset_ + 1]) == '*') {
                        consume(c);
                        consume(peek());
                        ++depth;
                    } else if (c.cp == U'*' && offset_ + 1 < source_.size() &&
                               static_cast<unsigned char>(source_[offset_ + 1]) == '/') {
                        consume(c);
                        consume(peek());
                        --depth;
                    } else {
                        consume(c);
                    }
                }
                continue;
            }
        }
        return;
    }
}

void Lexer::lexUnicodeEscape(const SourceLocation at, std::string& value) {
    const auto open = peek();
    if (open.len == 0 || open.cp != U'{') {
        report(Severity::Error, at, "expected '{' after '\\u'", 0, "MM-LEX-0003");
        return;
    }
    consume(open);
    std::uint32_t cp = 0;
    int digits = 0;
    for (;;) {
        const auto h = peek();
        if (h.len == 0) {
            report(Severity::Error, at, "unterminated '\\u{...}' escape", 0, "MM-LEX-0003");
            return;
        }
        if (h.cp == U'}') {
            consume(h);
            if (digits == 0) {
                report(Severity::Error, at, "empty Unicode escape '\\u{}'", 0, "MM-LEX-0003");
                return;
            }
            if (cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) {
                report(Severity::Error, at, "Unicode escape is not a valid code point", 0,
                       "MM-LEX-0003");
                return;
            }
            value += utf8::encode(cp);
            return;
        }
        if (digits >= 6) {
            report(Severity::Error, at, "too many digits in '\\u{...}' escape", 0, "MM-LEX-0003");
            return;
        }
        const int hv = hexValue(h.cp);
        if (hv < 0) {
            report(Severity::Error, at, "invalid hex digit in '\\u{...}' escape", 0, "MM-LEX-0003");
            return;
        }
        cp = (cp << 4) | static_cast<std::uint32_t>(hv);
        consume(h);
        ++digits;
    }
}

Token Lexer::lexIdentifier(const SourceLocation start) {
    const std::size_t tokOff = offset_;
    for (;;) {
        const auto d = peek();
        if (d.len == 0) break;
        if (!utf8::isIdentifierContinue(d.cp)) break;
        consume(d);
    }
    Token t;
    t.begin = start;
    t.end = location();
    t.lexeme = source_.substr(tokOff, offset_ - tokOff);
    t.kind = keywordFor(t.lexeme);
    if (t.kind == TokenKind::Identifier)
        t.literal = std::string(t.lexeme);  // keep the spelling handy
    return t;
}

Token Lexer::lexNumber(const SourceLocation start) {
    const std::size_t tokOff = offset_;
    std::string digits;
    std::size_t cpLen = 0;
    bool sawDot = false;

    for (;;) {
        const auto d = peek();
        if (d.len == 0) break;
        const int dv = utf8::digitValue(d.cp);
        if (dv >= 0) {
            digits.push_back(static_cast<char>('0' + dv));
            consume(d);
            ++cpLen;
            continue;
        }
        if (d.cp == U'.' && !sawDot) {
            const auto next = utf8::decodeAt(source_.data(), source_.size(), offset_ + 1);
            if (next.len != 0 && utf8::digitValue(next.cp) >= 0) {
                sawDot = true;
                digits.push_back('.');
                consume(d);
                ++cpLen;
                continue;
            }
        }
        break;
    }

    Token t;
    t.begin = start;
    t.end = location();
    t.lexeme = source_.substr(tokOff, offset_ - tokOff);

    const char* first = digits.data();
    const char* last = first + digits.size();
    if (!sawDot) {
        std::int64_t value = 0;
        const auto res = std::from_chars(first, last, value);
        if (res.ec == std::errc::result_out_of_range) {
            report(Severity::Error, start,
                   "integer literal is too large to fit in a signed 64-bit value", cpLen,
                   "MM-LEX-0005");
            value = INT64_MAX;
        } else if (res.ec != std::errc()) {
            report(Severity::Error, start, "invalid integer literal", cpLen, "MM-LEX-0006");
        }
        t.kind = TokenKind::IntegerLiteral;
        t.literal = value;
    } else {
        double value = 0.0;
        const auto res = std::from_chars(first, last, value);
        if (res.ec != std::errc()) {
            report(Severity::Error, start, "invalid floating-point literal", cpLen, "MM-LEX-0007");
        }
        t.kind = TokenKind::FloatLiteral;
        t.literal = value;
    }
    return t;
}

Token Lexer::lexString(const SourceLocation start) {
    const std::size_t tokOff = offset_;
    consume(peek());  // opening quote
    std::string value;

    for (;;) {
        const auto d = peek();
        if (d.len == 0) {
            report(Severity::Error, start, "unterminated string literal", 0, "MM-LEX-0004");
            break;
        }
        if (!d.valid) {  // malformed UTF-8 inside a string
            reportInvalidUtf8(d, location());
            consume(d);
            continue;
        }
        if (d.cp == U'"') {
            consume(d);
            break;
        }
        if (d.cp == U'\n') {
            report(Severity::Error, start, "unterminated string literal", 0, "MM-LEX-0004");
            break;
        }
        if (d.cp == U'\\') {
            const SourceLocation escAt = location();
            consume(d);
            const auto e = peek();
            if (e.len == 0 || e.cp == U'\n') {
                report(Severity::Error, start, "unterminated string literal", 0, "MM-LEX-0004");
                break;
            }
            if (!e.valid) {  // malformed UTF-8 after a backslash
                reportInvalidUtf8(e, location());
                consume(e);
                continue;
            }
            consume(e);
            switch (e.cp) {
                case U'n': value.push_back('\n'); break;
                case U't': value.push_back('\t'); break;
                case U'r': value.push_back('\r'); break;
                case U'0': value.push_back('\0'); break;
                case U'"': value.push_back('"'); break;
                case U'\\': value.push_back('\\'); break;
                case U'b': value.push_back('\b'); break;
                case U'f': value.push_back('\f'); break;
                case U'v': value.push_back('\v'); break;
                case U'u': lexUnicodeEscape(escAt, value); break;
                default: {
                    std::ostringstream msg;
                    msg << "unknown escape sequence '\\" << utf8::encode(e.cp) << "'";
                    report(Severity::Error, escAt, msg.str(), 0, "MM-LEX-0002");
                    value += utf8::encode(e.cp);
                    break;
                }
            }
            continue;
        }
        value.append(source_.substr(offset_, d.len));
        consume(d);
    }

    Token t;
    t.begin = start;
    t.end = location();
    t.lexeme = source_.substr(tokOff, offset_ - tokOff);
    t.kind = TokenKind::StringLiteral;
    t.literal = value;
    return t;
}

Token Lexer::lexOperatorOrPunctuation(const SourceLocation start) {
    const std::size_t tokOff = offset_;
    const auto d = peek();
    const std::uint32_t cp = d.cp;

    const auto two = [&](unsigned char c) {
        return offset_ + 1 < source_.size() &&
               static_cast<unsigned char>(source_[offset_ + 1]) == c;
    };

    TokenKind kind = TokenKind::EndOfFile;
    bool twoChar = false;
    switch (cp) {
        case U'(': kind = TokenKind::LeftParen; break;
        case U')': kind = TokenKind::RightParen; break;
        case U'{': kind = TokenKind::LeftBrace; break;
        case U'}': kind = TokenKind::RightBrace; break;
        case U'[': kind = TokenKind::LeftBracket; break;
        case U']': kind = TokenKind::RightBracket; break;
        case U';': kind = TokenKind::Semi; break;
        case U',': kind = TokenKind::Comma; break;
        case U':': kind = TokenKind::Colon; break;
        case U'.': kind = TokenKind::Dot; break;
        case U'?': kind = TokenKind::Question; break;
        case U'+':
            if (two('=')) { kind = TokenKind::PlusEqual; twoChar = true; }
            else if (two('+')) { kind = TokenKind::PlusPlus; twoChar = true; }
            else kind = TokenKind::Plus;
            break;
        case U'-':
            if (two('=')) { kind = TokenKind::MinusEqual; twoChar = true; }
            else if (two('-')) { kind = TokenKind::MinusMinus; twoChar = true; }
            else kind = TokenKind::Minus;
            break;
        case U'*':
            if (two('=')) { kind = TokenKind::StarEqual; twoChar = true; }
            else kind = TokenKind::Star;
            break;
        case U'/':
            if (two('=')) { kind = TokenKind::SlashEqual; twoChar = true; }
            else kind = TokenKind::Slash;
            break;
        case U'%':
            if (two('=')) { kind = TokenKind::PercentEqual; twoChar = true; }
            else kind = TokenKind::Percent;
            break;
        case U'=':
            if (two('=')) { kind = TokenKind::EqualEqual; twoChar = true; }
            else kind = TokenKind::Equal;
            break;
        case U'!':
            if (two('=')) { kind = TokenKind::BangEqual; twoChar = true; }
            else kind = TokenKind::Bang;
            break;
        case U'<':
            if (two('=')) { kind = TokenKind::LessEqual; twoChar = true; }
            else if (two('<')) { kind = TokenKind::ShiftLeft; twoChar = true; }
            else kind = TokenKind::Less;
            break;
        case U'>':
            if (two('=')) { kind = TokenKind::GreaterEqual; twoChar = true; }
            else if (two('>')) { kind = TokenKind::ShiftRight; twoChar = true; }
            else kind = TokenKind::Greater;
            break;
        case U'&':
            if (two('&')) { kind = TokenKind::AmpersandAmpersand; twoChar = true; }
            else kind = TokenKind::Ampersand;
            break;
        case U'|':
            if (two('|')) { kind = TokenKind::PipePipe; twoChar = true; }
            else kind = TokenKind::Pipe;
            break;
        case U'^': kind = TokenKind::Caret; break;
        case U'~': kind = TokenKind::Tilde; break;
        default: {
            if (!d.valid) {  // unreachable via nextToken(), kept as a safety net
                reportInvalidUtf8(d, start);
                consume(d);
                Token t;
                t.begin = start;
                t.end = location();
                t.lexeme = source_.substr(tokOff, offset_ - tokOff);
                t.kind = TokenKind::Invalid;
                return t;
            }
            std::ostringstream msg;
            msg << "unexpected character '" << utf8::encode(cp) << "' (U+" << std::hex
                << std::uppercase << cp << std::dec << ")";
            report(Severity::Error, start, msg.str(), 1, "MM-LEX-0009");
            consume(d);
            Token t;
            t.begin = start;
            t.end = location();
            t.lexeme = source_.substr(tokOff, offset_ - tokOff);
            t.kind = TokenKind::Invalid;
            return t;
        }
    }

    Token t;
    t.begin = start;
    consume(d);
    if (twoChar) consume(peek());
    t.end = location();
    t.lexeme = source_.substr(tokOff, offset_ - tokOff);
    t.kind = kind;
    return t;
}

Token Lexer::nextToken() {
    skipTrivia();
    const SourceLocation start = location();
    const auto d = peek();
    if (d.len == 0) {
        Token t;
        t.begin = start;
        t.end = start;
        return t;  // kind defaults to EndOfFile
    }
    if (utf8::isIdentifierStart(d.cp)) return lexIdentifier(start);
    if (utf8::isDigit(d.cp)) return lexNumber(start);
    if (d.cp == U'"') return lexString(start);
    return lexOperatorOrPunctuation(start);
}

std::vector<Token> Lexer::tokenize() {
    std::vector<Token> tokens;
    for (;;) {
        Token t = nextToken();
        const bool eof = (t.kind == TokenKind::EndOfFile);
        tokens.push_back(std::move(t));
        if (eof) break;
    }
    return tokens;
}

std::vector<Token> lex(std::string_view source, DiagnosticEngine& diags) {
    return Lexer(source, diags).tokenize();
}

}  // namespace mmplus