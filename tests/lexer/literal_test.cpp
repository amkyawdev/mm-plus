// Numeric and string literal handling, including Myanmar digits and escapes.
#include "tests/TestFramework.hpp"

#include "LexTestUtil.hpp"

namespace {

using mmplus::TokenKind;

}  // namespace

MM_TEST(myanmarDigits) {
    LexOutput out("၀ ၁၂၃ ၉");
    const auto& ts = out.tokens;
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(ts.size(), 4u);
    MM_CHECK(ts[0].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(ts[0].integerValue(), 0);
    MM_CHECK(ts[1].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(ts[1].integerValue(), 123);
    MM_CHECK_EQ(ts[2].integerValue(), 9);
    MM_CHECK_EQ(ts[2].lexeme, "၉");
}

MM_TEST(mixedAsciiAndMyanmarDigits) {
    LexOutput out("1၂3 ၄5");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(out.tokens[0].integerValue(), 123);
    MM_CHECK_EQ(out.tokens[1].integerValue(), 45);
}

MM_TEST(largeIntegersInRange) {
    LexOutput out("9223372036854775807 ၉၂၂၃၃၇၂၀၃၆၈၅၄၇၇၅၈၀၇");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(out.tokens[0].integerValue(), 9223372036854775807LL);
    MM_CHECK_EQ(out.tokens[1].integerValue(), 9223372036854775807LL);
}

MM_TEST(integerOverflowIsDiagnosed) {
    LexOutput out("9223372036854775808");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0005");
}

MM_TEST(integerValuePreservesLexeme) {
    LexOutput out("၀၀၇");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(out.tokens[0].integerValue(), 7);
    MM_CHECK_EQ(out.tokens[0].lexeme, "၀၀၇");
}

MM_TEST(floatLiterals) {
    LexOutput out("3.14 ၁.၅ 0.5");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 4u);
    MM_CHECK(ts[0].is(TokenKind::FloatLiteral));
    MM_CHECK_EQ(ts[0].floatValue(), 3.14);
    MM_CHECK_EQ(ts[1].floatValue(), 1.5);
    MM_CHECK_EQ(ts[2].floatValue(), 0.5);
    MM_CHECK_EQ(ts[1].lexeme, "၁.၅");
}

MM_TEST(trailingDotIsNotAFloat) {
    LexOutput out("1. 2");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 4u);
    MM_CHECK(ts[0].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(ts[0].integerValue(), 1);
    MM_CHECK(ts[1].is(TokenKind::Dot));
    MM_CHECK(ts[2].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(ts[2].integerValue(), 2);
}

MM_TEST(floatWithSecondDotSplits) {
    LexOutput out("1.5.3");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK(out.tokens[0].is(TokenKind::FloatLiteral));
    MM_CHECK_EQ(out.tokens[0].floatValue(), 1.5);
    MM_CHECK(out.tokens[1].is(TokenKind::Dot));
    MM_CHECK(out.tokens[2].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(out.tokens[2].integerValue(), 3);
}

MM_TEST(emptyStringLiteral) {
    LexOutput out("\"\"");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(out.tokens.size(), 2u);
    MM_CHECK(out.tokens[0].is(TokenKind::StringLiteral));
    MM_CHECK_EQ(*out.tokens[0].stringValue(), "");
}

MM_TEST(myanmarStringValue) {
    LexOutput out("\"မင်္ဂလာပါ\"");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(*out.tokens[0].stringValue(), "မင်္ဂလာပါ");
}

MM_TEST(stringEscapeSequences) {
    // Source: "a\n\t\"\\\0b"
    LexOutput out("\"a\\n\\t\\\"\\\\\\0b\"");
    MM_CHECK(out.diags.diagnostics().empty());
    const std::string* v = out.tokens[0].stringValue();
    MM_CHECK(v != nullptr);
    MM_CHECK_EQ(v->size(), 7u);
    MM_CHECK_EQ((*v)[0], 'a');
    MM_CHECK_EQ((*v)[1], '\n');
    MM_CHECK_EQ((*v)[2], '\t');
    MM_CHECK_EQ((*v)[3], '"');
    MM_CHECK_EQ((*v)[4], '\\');
    MM_CHECK_EQ((*v)[5], '\0');
    MM_CHECK_EQ((*v)[6], 'b');
}

MM_TEST(unicodeEscapes) {
    LexOutput out("\"\\u{1040}\\u{1F600}\"");
    MM_CHECK(out.diags.diagnostics().empty());
    MM_CHECK_EQ(*out.tokens[0].stringValue(), "၀😀");
}

MM_TEST(unknownEscapeIsDiagnosed) {
    LexOutput out("\"a\\qb\"");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0002");
}

MM_TEST(unterminatedStringIsDiagnosed) {
    LexOutput out("\"abc");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0004");
    MM_CHECK_EQ(out.tokens.size(), 2u);
    MM_CHECK(out.tokens[0].is(TokenKind::StringLiteral));
    MM_CHECK(out.tokens[1].is(TokenKind::EndOfFile));
}

MM_TEST(stringContentsAreLiteral) {
    // ; { // are data inside a string, not syntax
    LexOutput out("၎င်း(\"a;b{//c\\\\n\");");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 6u);
    MM_CHECK(ts[0].is(TokenKind::KwPrint));
    MM_CHECK(ts[2].is(TokenKind::StringLiteral));
    MM_CHECK_EQ(*ts[2].stringValue(), "a;b{//c\\n");
    MM_CHECK(ts[3].is(TokenKind::RightParen));
    MM_CHECK(ts[4].is(TokenKind::Semi));
}