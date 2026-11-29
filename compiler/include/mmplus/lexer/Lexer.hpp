#pragma once

#include "mmplus/diagnostics/Diagnostic.hpp"
#include "mmplus/lexer/Token.hpp"
#include "mmplus/lexer/Utf8.hpp"

#include <string_view>
#include <vector>

namespace mmplus {

// Scans a UTF-8 source buffer into a flat token stream.
//
// The source buffer must outlive the lexer and its tokens: every token holds a
// `std::string_view` into it. The input does not need to be pre-validated;
// malformed UTF-8 is diagnosed on the fly and scanning continues at the next
// byte so a sensible token stream is still produced.
class Lexer {
public:
    Lexer(std::string_view source, DiagnosticEngine& diags) : source_(source), diags_(diags) {}

    // Location of the next code point to be read.
    SourceLocation location() const { return {offset_, line_, column_}; }

    // Scan the whole input, producing every token (the stream ends with an
    // EndOfFile token).
    std::vector<Token> tokenize();

    // Scan a single token (public for focused tests and tools).
    Token nextToken();

private:
    utf8::Decoded peek(std::size_t ahead = 0) const;
    bool consume(utf8::Decoded d);

    void skipTrivia();
    Token lexIdentifier(SourceLocation start);
    Token lexNumber(SourceLocation start);
    Token lexString(SourceLocation start);
    Token lexOperatorOrPunctuation(SourceLocation start);
    void lexUnicodeEscape(const SourceLocation at, std::string& value);

    void report(Severity severity, SourceLocation at, std::string message, std::size_t length,
                std::string code);
    void reportInvalidUtf8(const utf8::Decoded& d, SourceLocation at);

    std::string_view source_;
    DiagnosticEngine& diags_;

    std::size_t offset_ = 0;
    std::uint32_t line_ = 1;
    std::uint32_t column_ = 1;
};

// Convenience: lex an entire source string. Equivalent to
// `Lexer(source, diags).tokenize()`.
std::vector<Token> lex(std::string_view source, DiagnosticEngine& diags);

}  // namespace mmplus