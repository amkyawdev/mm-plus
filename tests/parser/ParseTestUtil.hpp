#pragma once

#include "mmplus/diagnostics/Diagnostic.hpp"
#include "mmplus/lexer/Lexer.hpp"
#include "mmplus/parser/AST.hpp"
#include "mmplus/parser/Parser.hpp"

#include <cstddef>
#include <memory>
#include <string>
#include <utility>
#include <vector>

// Lexes a source string and (if lexing succeeded) parses it. The source buffer
// is kept alive for the lifetime of the output because tokens/AST keep views
// into it.
struct ParseOutput {
    std::string source;
    std::vector<mmplus::Token> tokens;
    mmplus::DiagnosticEngine diags;
    std::unique_ptr<mmplus::ProgramNode> program;

    explicit ParseOutput(std::string src) : source(std::move(src)) {
        tokens = mmplus::lex(source, diags);
        if (!diags.hasErrors()) program = mmplus::parse(tokens, diags);
    }

    bool hasErrors() const { return diags.hasErrors(); }
    std::size_t errorCount() const { return diags.errorCount(); }
    const mmplus::Diagnostic& diag(std::size_t i) const { return diags.diagnostics()[i]; }

    // Body of the first start block, or nullptr.
    const mmplus::BlockStmt* body() const {
        if (!program || program->starts.empty()) return nullptr;
        return program->starts[0]->body.get();
    }
};

template <typename T>
const T* as(const mmplus::Expr& e) {
    return dynamic_cast<const T*>(&e);
}

template <typename T>
const T* as(const mmplus::Stmt& s) {
    return dynamic_cast<const T*>(&s);
}