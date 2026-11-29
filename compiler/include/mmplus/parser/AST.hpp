#pragma once

#include "mmplus/lexer/Token.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace mmplus {

// Span of a node in the source: inclusive begin, exclusive end (matching the
// Token begin/end convention).
struct SourceSpan {
    SourceLocation begin;
    SourceLocation end;
};

// Base class for every AST node.
class AstNode {
public:
    virtual ~AstNode() = default;
    SourceSpan span;
};

// ------------------------------------------------------------------ Expression

class Expr : public AstNode {
public:
    ~Expr() override = default;
};

// Integer / float / string literals, and identifiers.
class IntLit final : public Expr {
public:
    std::int64_t value = 0;
};

class FloatLit final : public Expr {
public:
    double value = 0.0;
};

class StringLit final : public Expr {
public:
    std::string value;
};

class IdentExpr final : public Expr {
public:
    std::string name;
};

class ParenExpr final : public Expr {
public:
    std::unique_ptr<Expr> inner;
};

class UnaryExpr final : public Expr {  // prefix ! - ~ ++ --
public:
    TokenKind op = TokenKind::EndOfFile;
    std::unique_ptr<Expr> operand;
};

class PostfixExpr final : public Expr {  // postfix ++ --
public:
    TokenKind op = TokenKind::EndOfFile;
    std::unique_ptr<Expr> operand;
};

class BinaryExpr final : public Expr {  // left-associative binary operators
public:
    TokenKind op = TokenKind::EndOfFile;
    std::unique_ptr<Expr> lhs;
    std::unique_ptr<Expr> rhs;
};

class TernaryExpr final : public Expr {  // cond ? then : else
public:
    std::unique_ptr<Expr> condition;
    std::unique_ptr<Expr> thenExpr;
    std::unique_ptr<Expr> elseExpr;
};

class ListLit final : public Expr {  // [ elem, ... ]
public:
    std::vector<std::unique_ptr<Expr>> elements;
};

// ------------------------------------------------------------------ Statement

class Stmt : public AstNode {
public:
    ~Stmt() override = default;
};

class BlockStmt final : public Stmt {
public:
    std::vector<std::unique_ptr<Stmt>> statements;
};

class PrintStmt final : public Stmt {  // ၎င်း ( expr ) ;
public:
    std::unique_ptr<Expr> argument;
};

class ReturnStmt final : public Stmt {  // ပြန်ပြ [ expr ] ;
public:
    std::unique_ptr<Expr> value;  // null for an empty return
};

class ExprStmt final : public Stmt {  // expr ;
public:
    std::unique_ptr<Expr> expr;
};

class AssignStmt final : public Stmt {  // identifier assignOp expr ;
public:
    std::string name;
    TokenKind op = TokenKind::Equal;
    std::unique_ptr<Expr> value;
};

// ------------------------------------------------------------------ Program

class StartNode : public AstNode {  // စတင် block
public:
    std::unique_ptr<BlockStmt> body;
};

class ProgramNode : public AstNode {
public:
    std::vector<std::unique_ptr<StartNode>> starts;
};

// Human-readable dump of a parsed program (debugging / CLI / tests).
void dumpAst(const AstNode& node, std::ostream& os);

}  // namespace mmplus
