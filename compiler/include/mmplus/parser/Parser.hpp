#pragma once

#include "mmplus/diagnostics/Diagnostic.hpp"
#include "mmplus/lexer/Token.hpp"
#include "mmplus/parser/AST.hpp"

#include <memory>
#include <string>
#include <vector>

namespace mmplus {

// Recursive-descent parser over a token stream. It implements exactly the
// context-free grammar documented in docs/grammar.md (including operator
// precedence and associativity) and uses panic-mode recovery to resync at
// statement/block boundaries so one syntax error does not suppress later
// diagnostics.
//
// The parser takes ownership of a copy of the token vector. Tokens hold
// std::string_views into the source buffer that produced them, so that buffer
// must outlive the parser and its AST.
class Parser {
public:
    Parser(std::vector<Token> tokens, DiagnosticEngine& diags)
        : tokens_(std::move(tokens)), diags_(diags) {}

    std::unique_ptr<ProgramNode> parseProgram();

private:
    using ExprParseFn = std::unique_ptr<Expr> (Parser::*)();

    // Token cursor.
    bool isAtEnd() const;
    const Token& peek(std::size_t ahead = 0) const;
    const Token& previous() const;
    bool check(TokenKind kind) const;
    bool match(TokenKind kind);
    const Token& advance();

    // Diagnostics / recovery.
    void errorAt(const Token& tok, std::string message, std::string code);
    void synchronize();

    // Program / block structure.
    std::unique_ptr<StartNode> parseStartBlock();
    std::unique_ptr<BlockStmt> parseBlock();

    // Statements.
    std::unique_ptr<Stmt> parseStatement();
    std::unique_ptr<Stmt> parsePrintStatement();
    std::unique_ptr<Stmt> parseReturnStatement();
    std::unique_ptr<Stmt> parseAssignStatement();
    std::unique_ptr<Stmt> parseExpressionStatement();

    // Expressions (lowest to highest precedence, per docs/grammar.md).
    std::unique_ptr<Expr> parseExpr();  // ternary
    std::unique_ptr<Expr> parseTernary();
    std::unique_ptr<Expr> parseBinaryChain(ExprParseFn parseOperand, const TokenKind* ops,
                                           std::size_t nOps);
    std::unique_ptr<Expr> parseOr();
    std::unique_ptr<Expr> parseAnd();
    std::unique_ptr<Expr> parseEquality();
    std::unique_ptr<Expr> parseRelational();
    std::unique_ptr<Expr> parseShift();
    std::unique_ptr<Expr> parseAdditive();
    std::unique_ptr<Expr> parseMultiplicative();
    std::unique_ptr<Expr> parseUnary();
    std::unique_ptr<Expr> parsePostfix();
    std::unique_ptr<Expr> parsePrimary();

    std::vector<Token> tokens_;
    std::size_t index_ = 0;
    DiagnosticEngine& diags_;
};

// Convenience: parse a complete token stream (as produced by Lexer::tokenize)
// into a ProgramNode.
std::unique_ptr<ProgramNode> parse(const std::vector<Token>& tokens, DiagnosticEngine& diags);

}  // namespace mmplus
