// UTF-8 validation, error recovery, and diagnostic reporting.
#include "tests/TestFramework.hpp"

#include "LexTestUtil.hpp"

#include <sstream>

namespace {

using mmplus::SourceLocation;
using mmplus::TokenKind;

}  // namespace

MM_TEST(invalidLeadingByte) {
    LexOutput out(std::string("\xFF", 1));
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    const auto& d = out.diags.diagnostics()[0];
    MM_CHECK_EQ(d.code, "MM-LEX-0010");
    MM_CHECK(d.message.find("out of range") != std::string::npos);
    MM_CHECK_EQ(out.tokens.size(), 1u);
    MM_CHECK(out.tokens[0].is(TokenKind::EndOfFile));
}

MM_TEST(truncatedMultibyteSequence) {
    LexOutput out(std::string("\xE1\x80", 2));  // 3-byte lead + one continuation byte
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 2u);  // the truncated lead, then the stray continuation
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("truncated") != std::string::npos);
    MM_CHECK_EQ(out.tokens.size(), 1u);
    MM_CHECK(out.tokens[0].is(TokenKind::EndOfFile));
}

MM_TEST(strayContinuationByte) {
    LexOutput out(std::string("\x80", 1));
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("continuation") != std::string::npos);
}

MM_TEST(overlongEncoding) {
    LexOutput out(std::string("\xC0\x80", 2));  // 2-byte overlong NUL
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK(out.diags.diagnostics()[0].message.find("overlong") != std::string::npos);
    LexOutput out3(std::string("\xE0\x80\x80", 3));  // 3-byte overlong NUL
    MM_CHECK(out3.diags.hasErrors());
    MM_CHECK(out3.diags.diagnostics()[0].message.find("overlong") != std::string::npos);
}

MM_TEST(utf16SurrogatesRejected) {
    LexOutput out(std::string("\xED\xA0\x80", 3));  // encodes U+D800
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("surrogate") != std::string::npos);
}

MM_TEST(codePointAboveMaximumRejected) {
    LexOutput out(std::string("\xF4\x90\x80\x80", 4));  // encodes U+110000
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("out of range") != std::string::npos);
}

MM_TEST(unexpectedCharacterIsReportedAndSkipped) {
    LexOutput out("စတင် @ foo");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    const auto& msg = out.diags.diagnostics()[0].message;
    MM_CHECK(msg.find("U+40") != std::string::npos);
    // Tokens around the bad character still lex.
    MM_CHECK(out.tokens[0].is(TokenKind::KwStart));
    MM_CHECK(out.tokens[1].is(TokenKind::Invalid));
    MM_CHECK(out.tokens[2].is(TokenKind::Identifier));
    MM_CHECK_EQ(out.tokens[2].lexeme, "foo");
    MM_CHECK(out.tokens[3].is(TokenKind::EndOfFile));
}

MM_TEST(recoveryAfterInvalidUtf8) {
    LexOutput out(std::string("\x80") + "စတင်");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].location.column, 1u);
    // The malformed byte is skipped and tokenization resumes cleanly.
    MM_CHECK_EQ(out.tokens.size(), 2u);
    MM_CHECK(out.tokens[0].is(TokenKind::KwStart));
    MM_CHECK(out.tokens[1].is(TokenKind::EndOfFile));
}

MM_TEST(invalidUtf8InIdentifierRecovers) {
    LexOutput out("a\x80" "b");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK_EQ(out.diags.diagnostics()[0].location.column, 2u);
    MM_CHECK(out.tokens[0].is(TokenKind::Identifier));
    MM_CHECK_EQ(out.tokens[0].lexeme, "a");
    MM_CHECK(out.tokens[1].is(TokenKind::Identifier));
    MM_CHECK_EQ(out.tokens[1].lexeme, "b");
    MM_CHECK(out.tokens[2].is(TokenKind::EndOfFile));
}

MM_TEST(invalidUtf8InStringIsDiagnosed) {
    LexOutput out("\"a\x80" "b\"");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK_EQ(out.diags.diagnostics()[0].location.column, 3u);  // '"' a <bad>
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 2u);
    MM_CHECK(ts[0].is(TokenKind::StringLiteral));
    MM_CHECK_EQ(*ts[0].stringValue(), "ab");  // the bad byte is dropped from the value
    MM_CHECK(ts[1].is(TokenKind::EndOfFile));
}

MM_TEST(invalidUtf8AfterBackslashInString) {
    LexOutput out("\"\\\x80z\"");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK_EQ(*out.tokens[0].stringValue(), "z");
}

MM_TEST(invalidUtf8InLineComment) {
    LexOutput out("1 // a\xC0\x80 b\n2");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("overlong") != std::string::npos);
    MM_CHECK_EQ(out.diags.errorCount(), 2u);  // both bytes of the overlong pair
    // Comments stay comments: only the two integers produce tokens.
    MM_CHECK_EQ(out.tokens.size(), 3u);
    MM_CHECK_EQ(out.tokens[0].integerValue(), 1);
    MM_CHECK_EQ(out.tokens[1].integerValue(), 2);
    MM_CHECK(out.tokens[2].is(TokenKind::EndOfFile));
}

MM_TEST(invalidUtf8InBlockComment) {
    LexOutput out("1 /* j\xE1" "k */ 2");  // E1 followed by 'k' (not a continuation byte)
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0010");
    MM_CHECK(out.diags.diagnostics()[0].message.find("continuation") != std::string::npos);
    MM_CHECK_EQ(out.tokens.size(), 3u);
    MM_CHECK_EQ(out.tokens[0].integerValue(), 1);
    MM_CHECK_EQ(out.tokens[1].integerValue(), 2);
    MM_CHECK(out.tokens[2].is(TokenKind::EndOfFile));
}

MM_TEST(validUnicodeInStringsAndComments) {
    LexOutput out("၎င်း(\"မင်္ဂလာပါ 😀\"); // မှတ်ချက်\n/* ကမ္ဘာကြီး */");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 6u);
    MM_CHECK(ts[0].is(TokenKind::KwPrint));
    MM_CHECK(ts[1].is(TokenKind::LeftParen));
    MM_CHECK(ts[2].is(TokenKind::StringLiteral));
    MM_CHECK_EQ(*ts[2].stringValue(), "မင်္ဂလာပါ 😀");
    MM_CHECK(ts[3].is(TokenKind::RightParen));
    MM_CHECK(ts[4].is(TokenKind::Semi));
    MM_CHECK(ts[5].is(TokenKind::EndOfFile));
}

MM_TEST(unterminatedBlockComment) {
    LexOutput out("1 /* never closed");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].code, "MM-LEX-0001");
    // Everything after /* is consumed by the comment; only the integer remains.
    MM_CHECK_EQ(out.tokens.size(), 2u);
    MM_CHECK_EQ(out.tokens[0].integerValue(), 1);
}

MM_TEST(blockCommentReportsAtOpening) {
    LexOutput out("/* oops");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.diagnostics()[0].location.line, 1u);
    MM_CHECK_EQ(out.diags.diagnostics()[0].location.column, 1u);
}

MM_TEST(scalarValueLocation) {
    LexOutput out("_x\n");
    const SourceLocation loc = out.tokens[0].begin;
    MM_CHECK_EQ(loc.offset, 0u);
    MM_CHECK_EQ(loc.line, 1u);
    MM_CHECK_EQ(loc.column, 1u);
}

MM_TEST(renderedDiagnosticContainsSourceAndCaret) {
    LexOutput out("name\n@");
    MM_CHECK(out.diags.hasErrors());
    std::ostringstream os;
    out.diags.render(os, out.source, "t.m");
    const std::string text = os.str();
    MM_CHECK(text.find("t.m:2:1: error:") != std::string::npos);
    MM_CHECK(text.find('^') != std::string::npos);
    MM_CHECK(text.find("@") != std::string::npos);
}

MM_TEST(multipleDiagnosticsAreCollected) {
    LexOutput out("@ @ @");
    MM_CHECK(out.diags.hasErrors());
    MM_CHECK_EQ(out.diags.errorCount(), 3u);
    MM_CHECK_EQ(out.diags.diagnostics().size(), 3u);
}

MM_TEST(warningAndNoteSeveritiesRender) {
    mmplus::DiagnosticEngine diags;
    diags.warning({0, 1, 1}, "a warning");
    diags.report(mmplus::Severity::Note, {1, 1, 2}, "a note");
    std::ostringstream os;
    diags.render(os, "warning\nnote", "x.m");
    const std::string out = os.str();
    MM_CHECK(out.find("x.m:1:1: warning:") != std::string::npos);
    MM_CHECK(out.find("x.m:1:2: note:") != std::string::npos);
    MM_CHECK(!diags.hasErrors());
    MM_CHECK_EQ(diags.warningCount(), 1u);
    MM_CHECK_EQ(diags.errorCount(), 0u);
}