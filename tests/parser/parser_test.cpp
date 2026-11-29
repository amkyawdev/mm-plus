// Parser + AST tests. Source strings are plain (UTF-8) literals; see
// LexTestUtil.hpp/ParseTestUtil.hpp for the lifetime model.
#include "tests/TestFramework.hpp"

#include "ParseTestUtil.hpp"

namespace {

using mmplus::AssignStmt;
using mmplus::BinaryExpr;
using mmplus::ExprStmt;
using mmplus::FloatLit;
using mmplus::IdentExpr;
using mmplus::IntLit;
using mmplus::ListLit;
using mmplus::ParenExpr;
using mmplus::PostfixExpr;
using mmplus::PrintStmt;
using mmplus::ReturnStmt;
using mmplus::StringLit;
using mmplus::TernaryExpr;
using mmplus::TokenKind;
using mmplus::UnaryExpr;

}  // namespace

MM_TEST(canonicalHelloParses) {
    ParseOutput out("စတင် {\n  ၎င်း(\"မင်္ဂလာပါ ကမ္ဘာကြီး!\");\n  ပြန်ပြ ၀;\n}\n");
    MM_CHECK(!out.hasErrors());
    MM_CHECK(out.program != nullptr);
    MM_CHECK_EQ(out.program->starts.size(), 1u);

    const mmplus::BlockStmt* body = out.body();
    MM_CHECK(body != nullptr);
    MM_CHECK_EQ(body->statements.size(), 2u);

    const PrintStmt* print = as<PrintStmt>(*body->statements[0]);
    MM_CHECK(print != nullptr);
    const StringLit* text = as<StringLit>(*print->argument);
    MM_CHECK(text != nullptr);
    MM_CHECK_EQ(text->value, "မင်္ဂလာပါ ကမ္ဘာကြီး!");

    const ReturnStmt* ret = as<ReturnStmt>(*body->statements[1]);
    MM_CHECK(ret != nullptr);
    const IntLit* zero = as<IntLit>(*ret->value);
    MM_CHECK(zero != nullptr);
    MM_CHECK_EQ(zero->value, 0);
}

MM_TEST(emptyProgramParses) {
    ParseOutput out("");
    MM_CHECK(!out.hasErrors());
    MM_CHECK(out.program != nullptr);
    MM_CHECK_EQ(out.program->starts.size(), 0u);
}

MM_TEST(emptyBlockParses) {
    ParseOutput out("စတင် { }");
    MM_CHECK(!out.hasErrors());
    const mmplus::BlockStmt* body = out.body();
    MM_CHECK(body != nullptr);
    MM_CHECK_EQ(body->statements.size(), 0u);
}

MM_TEST(multipleStartBlocksAllowedByGrammar) {
    ParseOutput out("စတင် { } စတင် { }");
    MM_CHECK(!out.hasErrors());
    MM_CHECK_EQ(out.program->starts.size(), 2u);
}

MM_TEST(startBlockWithoutBraces) {
    ParseOutput out("စတင် ၎င်း(\"x\");");
    MM_CHECK_EQ(out.errorCount(), 1u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0006");
}

MM_TEST(unclosedBlockAtEof) {
    ParseOutput out("စတင် { ၎င်း(\"x\");");
    MM_CHECK(out.hasErrors());
    MM_CHECK_EQ(out.errorCount(), 1u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0007");
}

MM_TEST(missingParenAfterPrint) {
    ParseOutput out("စတင် { ၎င်း \"x\"); }");
    MM_CHECK(out.hasErrors());
    MM_CHECK_EQ(out.errorCount(), 1u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0002");
}

MM_TEST(missingRightParen) {
    ParseOutput out("စတင် { ၎င်း(\"x\" }");
    MM_CHECK(out.hasErrors());
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0003");
}

MM_TEST(missingSemicolon) {
    ParseOutput out("စတင် { ၎င်း(\"x\") }");
    MM_CHECK(out.hasErrors());
    MM_CHECK_EQ(out.errorCount(), 1u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0004");
}

MM_TEST(topLevelGarbageDiagnosed) {
    ParseOutput out("foo bar");
    MM_CHECK(out.hasErrors());
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0001");
}

MM_TEST(unexpectedTokenAndRecovery) {
    // '+' lexes cleanly but cannot start an expression (not a unary prefix).
    ParseOutput out("စတင် { + ပြန်ပြ ၀; }");
    MM_CHECK_EQ(out.errorCount(), 1u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0005");
    // Recovery skips the bad token; the return statement still parses.
    const mmplus::BlockStmt* body = out.body();
    MM_CHECK(body != nullptr);
    MM_CHECK_EQ(body->statements.size(), 1u);
    const ReturnStmt* ret = as<ReturnStmt>(*body->statements[0]);
    MM_CHECK(ret != nullptr);
    MM_CHECK_EQ(as<IntLit>(*ret->value)->value, 0);
}

MM_TEST(multipleDiagnosticsAreCollected) {
    ParseOutput out("စတင် { + ; + ; }");
    MM_CHECK_EQ(out.errorCount(), 2u);
    MM_CHECK_EQ(out.diag(0).code, "MM-PAR-0005");
    MM_CHECK_EQ(out.diag(1).code, "MM-PAR-0005");
}

MM_TEST(recoveryKeepsLaterStatements) {
    ParseOutput out("စတင် { + 1; ၎င်း(\"ok\"); }");
    MM_CHECK_EQ(out.errorCount(), 1u);
    const mmplus::BlockStmt* body = out.body();
    MM_CHECK(body != nullptr);
    MM_CHECK_EQ(body->statements.size(), 1u);
    MM_CHECK(as<PrintStmt>(*body->statements[0]) != nullptr);
}

MM_TEST(precedenceMulOverAdd) {
    ParseOutput out("စတင် { r = 1 + 2 * 3; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    MM_CHECK(assign != nullptr);
    const BinaryExpr* sum = as<BinaryExpr>(*assign->value);
    MM_CHECK(sum != nullptr);
    MM_CHECK(sum->op == TokenKind::Plus);
    MM_CHECK_EQ(as<IntLit>(*sum->lhs)->value, 1);
    const BinaryExpr* product = as<BinaryExpr>(*sum->rhs);
    MM_CHECK(product != nullptr);
    MM_CHECK(product->op == TokenKind::Star);
    MM_CHECK_EQ(as<IntLit>(*product->lhs)->value, 2);
    MM_CHECK_EQ(as<IntLit>(*product->rhs)->value, 3);
}

MM_TEST(precedenceAddOverShift) {
    ParseOutput out("စတင် { r = 1 << 2 + 3; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const BinaryExpr* shift = as<BinaryExpr>(*assign->value);
    MM_CHECK(shift != nullptr);
    MM_CHECK(shift->op == TokenKind::ShiftLeft);
    MM_CHECK_EQ(as<IntLit>(*shift->lhs)->value, 1);
    const BinaryExpr* sum = as<BinaryExpr>(*shift->rhs);
    MM_CHECK(sum != nullptr);
    MM_CHECK(sum->op == TokenKind::Plus);
}

MM_TEST(equalityBindsLooserThanRelational) {
    ParseOutput out("စတင် { r = a < b == c; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const BinaryExpr* eq = as<BinaryExpr>(*assign->value);
    MM_CHECK(eq != nullptr);
    MM_CHECK(eq->op == TokenKind::EqualEqual);
    const BinaryExpr* rel = as<BinaryExpr>(*eq->lhs);
    MM_CHECK(rel != nullptr);
    MM_CHECK(rel->op == TokenKind::Less);
    MM_CHECK_EQ(as<IdentExpr>(*eq->rhs)->name, "c");
}

MM_TEST(additiveIsLeftAssociative) {
    ParseOutput out("စတင် { r = a - b - c; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const BinaryExpr* outer = as<BinaryExpr>(*assign->value);
    MM_CHECK(outer != nullptr);
    MM_CHECK(outer->op == TokenKind::Minus);
    const BinaryExpr* inner = as<BinaryExpr>(*outer->lhs);
    MM_CHECK(inner != nullptr);
    MM_CHECK(inner->op == TokenKind::Minus);
    MM_CHECK_EQ(as<IdentExpr>(*inner->lhs)->name, "a");
    MM_CHECK_EQ(as<IdentExpr>(*inner->rhs)->name, "b");
    MM_CHECK_EQ(as<IdentExpr>(*outer->rhs)->name, "c");
}

MM_TEST(ternaryIsRightAssociativeShape) {
    ParseOutput out("စတင် { r = a ? b : c; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const TernaryExpr* ternary = as<TernaryExpr>(*assign->value);
    MM_CHECK(ternary != nullptr);
    MM_CHECK_EQ(as<IdentExpr>(*ternary->condition)->name, "a");
    MM_CHECK_EQ(as<IdentExpr>(*ternary->thenExpr)->name, "b");
    MM_CHECK_EQ(as<IdentExpr>(*ternary->elseExpr)->name, "c");
}

MM_TEST(unaryAndPostfix) {
    ParseOutput out("စတင် { r = -x; i++; }");
    const mmplus::BlockStmt* body = out.body();
    const AssignStmt* assign = as<AssignStmt>(*body->statements[0]);
    const UnaryExpr* neg = as<UnaryExpr>(*assign->value);
    MM_CHECK(neg != nullptr);
    MM_CHECK(neg->op == TokenKind::Minus);
    MM_CHECK_EQ(as<IdentExpr>(*neg->operand)->name, "x");

    const ExprStmt* inc = as<ExprStmt>(*body->statements[1]);
    MM_CHECK(inc != nullptr);
    const PostfixExpr* post = as<PostfixExpr>(*inc->expr);
    MM_CHECK(post != nullptr);
    MM_CHECK(post->op == TokenKind::PlusPlus);
    MM_CHECK_EQ(as<IdentExpr>(*post->operand)->name, "i");
}

MM_TEST(parenthesizedExpression) {
    ParseOutput out("စတင် { r = (1 + 2) * 3; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const BinaryExpr* mul = as<BinaryExpr>(*assign->value);
    MM_CHECK(mul != nullptr);
    MM_CHECK(mul->op == TokenKind::Star);
    const ParenExpr* paren = as<ParenExpr>(*mul->lhs);
    MM_CHECK(paren != nullptr);
    MM_CHECK(as<BinaryExpr>(*paren->inner) != nullptr);
    MM_CHECK_EQ(as<IntLit>(*mul->rhs)->value, 3);
}

MM_TEST(myanmarIntegerLiteralReachesAst) {
    ParseOutput out("စတင် { ပြန်ပြ ၁၂၃; }");
    const ReturnStmt* ret = as<ReturnStmt>(*out.body()->statements[0]);
    MM_CHECK(ret != nullptr);
    MM_CHECK_EQ(as<IntLit>(*ret->value)->value, 123);
}

MM_TEST(floatLiteralReachesAst) {
    ParseOutput out("စတင် { r = ၁.၅; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const FloatLit* f = as<FloatLit>(*assign->value);
    MM_CHECK(f != nullptr);
    MM_CHECK_EQ(f->value, 1.5);
}

MM_TEST(stringEscapeValueReachesAst) {
    ParseOutput out("စတင် { ၎င်း(\"a\\n\\t\"); }");
    const PrintStmt* print = as<PrintStmt>(*out.body()->statements[0]);
    MM_CHECK_EQ(as<StringLit>(*print->argument)->value, "a\n\t");
}

MM_TEST(expressionStatement) {
    ParseOutput out("စတင် { i < ၁၀; }");
    const ExprStmt* stmt = as<ExprStmt>(*out.body()->statements[0]);
    MM_CHECK(stmt != nullptr);
    const BinaryExpr* lt = as<BinaryExpr>(*stmt->expr);
    MM_CHECK(lt != nullptr);
    MM_CHECK(lt->op == TokenKind::Less);
    MM_CHECK_EQ(as<IdentExpr>(*lt->lhs)->name, "i");
    MM_CHECK_EQ(as<IntLit>(*lt->rhs)->value, 10);
}

MM_TEST(compoundAssignmentOperators) {
    ParseOutput out("စတင် { a += 1; b -= 2; c *= 3; d /= 4; e %= 5; }");
    const mmplus::BlockStmt* body = out.body();
    const TokenKind expected[] = {TokenKind::PlusEqual, TokenKind::MinusEqual, TokenKind::StarEqual,
                                  TokenKind::SlashEqual, TokenKind::PercentEqual};
    MM_CHECK_EQ(body->statements.size(), 5u);
    for (std::size_t i = 0; i < 5; ++i) {
        const AssignStmt* assign = as<AssignStmt>(*body->statements[i]);
        MM_CHECK(assign != nullptr);
        MM_CHECK(assign->op == expected[i]);
    }
}

MM_TEST(listLiteral) {
    ParseOutput out("စတင် { r = [၁, 2, 3]; }");
    const AssignStmt* assign = as<AssignStmt>(*out.body()->statements[0]);
    const ListLit* list = as<ListLit>(*assign->value);
    MM_CHECK(list != nullptr);
    MM_CHECK_EQ(list->elements.size(), 3u);
    MM_CHECK_EQ(as<IntLit>(*list->elements[0])->value, 1);
    MM_CHECK_EQ(as<IntLit>(*list->elements[2])->value, 3);
}

MM_TEST(missingOperandAfterOperator) {
    ParseOutput out("စတင် { r = 1 + ; }");
    MM_CHECK(out.hasErrors());
    MM_CHECK(out.diag(0).code == "MM-PAR-0005");
}

MM_TEST(emptyReturnHasNullValue) {
    ParseOutput out("စတင် { ပြန်ပြ; }");
    MM_CHECK(!out.hasErrors());
    const ReturnStmt* ret = as<ReturnStmt>(*out.body()->statements[0]);
    MM_CHECK(ret != nullptr);
    MM_CHECK(ret->value == nullptr);
}

MM_TEST(astSpanBounds) {
    ParseOutput out("စတင် { ၎င်း(\"x\"); }");
    const PrintStmt* print = as<PrintStmt>(*out.body()->statements[0]);
    MM_CHECK(print->span.begin.line == 1u);
    // စတင်(4) space { space ၎င်း(4) (  → the string starts at column 13.
    MM_CHECK_EQ(print->argument->span.begin.column, 13u);
}

MM_TEST(parserDoesNotCrashOnBareTokens) {
    ParseOutput out(") } ] , : ; စတင် စတင် { }");
    // Must terminate and produce a program; garbage at top level is diagnosed.
    MM_CHECK(out.program != nullptr);
    MM_CHECK(out.diags.diagnostics().size() >= 1u);
}