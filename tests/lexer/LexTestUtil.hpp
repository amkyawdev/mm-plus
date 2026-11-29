#pragma once

#include "mmplus/diagnostics/Diagnostic.hpp"
#include "mmplus/lexer/Lexer.hpp"

#include <string>
#include <utility>
#include <vector>

// Lexes a source string and keeps the source buffer alive for the lifetime of
// the output. Tokens hold std::string_views into that buffer, so the buffer
// must outlive them.
//
// Source text is given as ordinary narrow string literals; on GCC/Clang with
// the default settings these are UTF-8 encoded, which is what the lexer
// expects.
struct LexOutput {
    std::string source;
    std::vector<mmplus::Token> tokens;
    mmplus::DiagnosticEngine diags;

    explicit LexOutput(std::string src) : source(std::move(src)) {
        tokens = mmplus::lex(source, diags);
    }
};