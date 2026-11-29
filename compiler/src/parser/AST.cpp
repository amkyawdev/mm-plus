#include "mmplus/parser/AST.hpp"

#include <ostream>
#include <string>

namespace mmplus {
namespace {

void indent(std::ostream& os, int depth) {
    os << std::string(static_cast<std::size_t>(depth) * 2, ' ');
}

void dumpExpr(std::ostream& os, const Expr& e, int depth) {
    if (const auto* n = dynamic_cast<const IntLit*>(&e)) {
        indent(os, depth);
        os << "IntLit " << n->value << '\n';
    } else if (const auto* n = dynamic_cast<const FloatLit*>(&e)) {
        indent(os, depth);
        os << "FloatLit " << n->value << '\n';
    } else if (const auto* n = dynamic_cast<const StringLit*>(&e)) {
        indent(os, depth);
        os << "StringLit \"" << n->value << "\"\n";
    } else if (const auto* n = dynamic_cast<const IdentExpr*>(&e)) {
        indent(os, depth);
        os << "Ident " << n->name << '\n';
    } else if (const auto* n = dynamic_cast<const ParenExpr*>(&e)) {
        indent(os, depth);
        os << "Paren\n";
        dumpExpr(os, *n->inner, depth + 1);
    } else if (const auto* n = dynamic_cast<const UnaryExpr*>(&e)) {
        indent(os, depth);
        os << "Unary " << tokenKindName(n->op) << '\n';
        dumpExpr(os, *n->operand, depth + 1);
    } else if (const auto* n = dynamic_cast<const PostfixExpr*>(&e)) {
        indent(os, depth);
        os << "Postfix " << tokenKindName(n->op) << '\n';
        dumpExpr(os, *n->operand, depth + 1);
    } else if (const auto* n = dynamic_cast<const BinaryExpr*>(&e)) {
        indent(os, depth);
        os << "Binary " << tokenKindName(n->op) << '\n';
        dumpExpr(os, *n->lhs, depth + 1);
        dumpExpr(os, *n->rhs, depth + 1);
    } else if (const auto* n = dynamic_cast<const TernaryExpr*>(&e)) {
        indent(os, depth);
        os << "Ternary\n";
        dumpExpr(os, *n->condition, depth + 1);
        dumpExpr(os, *n->thenExpr, depth + 1);
        dumpExpr(os, *n->elseExpr, depth + 1);
    } else if (const auto* n = dynamic_cast<const ListLit*>(&e)) {
        indent(os, depth);
        os << "List [" << n->elements.size() << "]\n";
        for (const auto& element : n->elements) dumpExpr(os, *element, depth + 1);
    }
}

void dumpStmt(std::ostream& os, const Stmt& s, int depth) {
    if (const auto* n = dynamic_cast<const BlockStmt*>(&s)) {
        indent(os, depth);
        os << "Block [" << n->statements.size() << "]\n";
        for (const auto& stmt : n->statements) dumpStmt(os, *stmt, depth + 1);
    } else if (const auto* n = dynamic_cast<const PrintStmt*>(&s)) {
        indent(os, depth);
        os << "Print\n";
        dumpExpr(os, *n->argument, depth + 1);
    } else if (const auto* n = dynamic_cast<const ReturnStmt*>(&s)) {
        indent(os, depth);
        os << "Return\n";
        if (n->value) dumpExpr(os, *n->value, depth + 1);
    } else if (const auto* n = dynamic_cast<const ExprStmt*>(&s)) {
        indent(os, depth);
        os << "ExprStmt\n";
        dumpExpr(os, *n->expr, depth + 1);
    } else if (const auto* n = dynamic_cast<const AssignStmt*>(&s)) {
        indent(os, depth);
        os << "Assign " << n->name << ' ' << tokenKindName(n->op) << '\n';
        dumpExpr(os, *n->value, depth + 1);
    }
}

}  // namespace

void dumpAst(const AstNode& node, std::ostream& os) {
    if (const auto* program = dynamic_cast<const ProgramNode*>(&node)) {
        os << "Program [" << program->starts.size() << " start block(s)]\n";
        for (const auto& start : program->starts) {
            indent(os, 1);
            os << "Start\n";
            dumpStmt(os, *start->body, 2);
        }
        return;
    }
    if (const auto* start = dynamic_cast<const StartNode*>(&node)) {
        os << "Start\n";
        dumpStmt(os, *start->body, 1);
        return;
    }
    dumpStmt(os, static_cast<const Stmt&>(node), 0);
}

}  // namespace mmplus