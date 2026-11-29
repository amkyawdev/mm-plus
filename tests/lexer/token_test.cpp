// Basic tokenization: keywords, identifiers, punctuation, operators, comments,
// source locations. Source strings are plain (UTF-8) literals; see
// LexTestUtil.hpp.
#include "tests/TestFramework.hpp"

#include "LexTestUtil.hpp"

namespace {

using mmplus::TokenKind;

}  // namespace

MM_TEST(canonicalHelloProgram) {
    LexOutput out("စတင် {\n"
                  "\t၎င်း(\"မင်္ဂလာပါ ကမ္ဘာကြီး!\");\n"
                  "\tပြန်ပြ ၀;\n"
                  "}\n");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 12u);
    MM_CHECK(ts[0].is(TokenKind::KwStart));
    MM_CHECK(ts[1].is(TokenKind::LeftBrace));
    MM_CHECK(ts[2].is(TokenKind::KwPrint));
    MM_CHECK(ts[3].is(TokenKind::LeftParen));
    MM_CHECK(ts[4].is(TokenKind::StringLiteral));
    MM_CHECK(ts[5].is(TokenKind::RightParen));
    MM_CHECK(ts[6].is(TokenKind::Semi));
    MM_CHECK(ts[7].is(TokenKind::KwReturn));
    MM_CHECK(ts[8].is(TokenKind::IntegerLiteral));
    MM_CHECK_EQ(ts[8].integerValue(), 0);
    MM_CHECK(ts[9].is(TokenKind::Semi));
    MM_CHECK(ts[10].is(TokenKind::RightBrace));
    MM_CHECK(ts[11].is(TokenKind::EndOfFile));

    MM_CHECK_EQ(ts[0].lexeme, "စတင်");
    MM_CHECK_EQ(ts[4].lexeme, "\"မင်္ဂလာပါ ကမ္ဘာကြီး!\"");

    const std::string* sv = ts[4].stringValue();
    MM_CHECK(sv != nullptr);
    MM_CHECK_EQ(*sv, "မင်္ဂလာပါ ကမ္ဘာကြီး!");
    MM_CHECK_EQ(ts[8].lexeme, "၀");
}

MM_TEST(keywordMappings) {
    LexOutput out("စတင် ၎င်း ပြန်ပြ");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 4u);
    MM_CHECK(ts[0].is(TokenKind::KwStart));
    MM_CHECK(ts[1].is(TokenKind::KwPrint));
    MM_CHECK(ts[2].is(TokenKind::KwReturn));
    MM_CHECK_EQ(ts[0].lexeme, "စတင်");
    MM_CHECK_EQ(ts[1].lexeme, "၎င်း");
    MM_CHECK_EQ(ts[2].lexeme, "ပြန်ပြ");
    MM_CHECK(ts[3].is(TokenKind::EndOfFile));
}

MM_TEST(keywordPrefixesAreIdentifiers) {
    LexOutput out("စတင်း စတင် ၎င်းက ၎င်း ပြန်ပြက ပြန်ပြ");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 7u);
    MM_CHECK(ts[0].is(TokenKind::Identifier));
    MM_CHECK(ts[1].is(TokenKind::KwStart));
    MM_CHECK(ts[2].is(TokenKind::Identifier));
    MM_CHECK(ts[3].is(TokenKind::KwPrint));
    MM_CHECK(ts[4].is(TokenKind::Identifier));
    MM_CHECK(ts[5].is(TokenKind::KwReturn));
    MM_CHECK(ts[6].is(TokenKind::EndOfFile));
}

MM_TEST(identifierCharacters) {
    LexOutput out("name _tmp အမည် name1 _၁ foo_bar");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 7u);
    MM_CHECK(ts[0].is(TokenKind::Identifier));
    MM_CHECK_EQ(ts[0].lexeme, "name");
    MM_CHECK_EQ(ts[1].lexeme, "_tmp");
    MM_CHECK_EQ(ts[2].lexeme, "အမည်");
    MM_CHECK_EQ(ts[3].lexeme, "name1");
    MM_CHECK_EQ(ts[4].lexeme, "_၁");
    MM_CHECK_EQ(ts[5].lexeme, "foo_bar");
}

MM_TEST(punctuationAndOperators) {
    LexOutput out("(){}[];,:.? + - * / % = == != < <= > >= && || & | ! ++ -- += -= *= /= %= "
                  "<< >> ^ ~");
    const auto& ts = out.tokens;
    const TokenKind expected[] = {
        TokenKind::LeftParen, TokenKind::RightParen,
        TokenKind::LeftBrace, TokenKind::RightBrace,
        TokenKind::LeftBracket, TokenKind::RightBracket,
        TokenKind::Semi, TokenKind::Comma,
        TokenKind::Colon, TokenKind::Dot, TokenKind::Question,
        TokenKind::Plus, TokenKind::Minus, TokenKind::Star,
        TokenKind::Slash, TokenKind::Percent,
        TokenKind::Equal, TokenKind::EqualEqual, TokenKind::BangEqual,
        TokenKind::Less, TokenKind::LessEqual, TokenKind::Greater, TokenKind::GreaterEqual,
        TokenKind::AmpersandAmpersand, TokenKind::PipePipe,
        TokenKind::Ampersand, TokenKind::Pipe, TokenKind::Bang,
        TokenKind::PlusPlus, TokenKind::MinusMinus,
        TokenKind::PlusEqual, TokenKind::MinusEqual,
        TokenKind::StarEqual, TokenKind::SlashEqual, TokenKind::PercentEqual,
        TokenKind::ShiftLeft, TokenKind::ShiftRight,
        TokenKind::Caret, TokenKind::Tilde,
        TokenKind::EndOfFile,
    };
    MM_CHECK_EQ(ts.size(), sizeof(expected) / sizeof(expected[0]));
    for (std::size_t i = 0; i < ts.size(); ++i) {
        if (!ts[i].is(expected[i])) {
            ::mmtest::fail(__FILE__, __LINE__,
                           "token " + std::to_string(i) + ": expected " +
                               mmplus::tokenKindName(expected[i]) + ", got " +
                               mmplus::tokenKindName(ts[i].kind) + " (" + ts[i].describe() + ")");
        }
    }
    MM_CHECK_EQ(ts[2].lexeme, "{");
    MM_CHECK_EQ(ts[30].lexeme, "+=");
}

MM_TEST(locationsAcrossLines) {
    LexOutput out("စတင်\n"
                  "  name\n"
                  "\t၎င်း\n");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts[0].begin.line, 1u);
    MM_CHECK_EQ(ts[0].begin.column, 1u);
    MM_CHECK_EQ(ts[1].begin.line, 2u);
    MM_CHECK_EQ(ts[1].begin.column, 3u);
    MM_CHECK_EQ(ts[2].begin.line, 3u);
    MM_CHECK_EQ(ts[2].begin.column, 9u);  // tab at column 1 moves to the col-9 tab stop
    MM_CHECK(ts[3].is(TokenKind::EndOfFile));
    MM_CHECK_EQ(ts[3].begin.line, 4u);
    MM_CHECK_EQ(ts[3].begin.column, 1u);
}

MM_TEST(columnsCountCodePointsNotBytes) {
    LexOutput out("a ဘ c");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts[0].begin.column, 1u);
    MM_CHECK_EQ(ts[1].begin.column, 3u);  // 'ဘ' is 3 bytes but one column
    MM_CHECK_EQ(ts[2].begin.column, 5u);
}

MM_TEST(tokenRanges) {
    LexOutput out("၁၂၃");
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts[0].begin.line, 1u);
    MM_CHECK_EQ(ts[0].begin.column, 1u);
    MM_CHECK_EQ(ts[0].end.column, 4u);  // 3 digits -> columns 1..4
}

MM_TEST(commentsAreSkipped) {
    LexOutput out("1 // line comment\n"
                  "2 /* block */ 3 /* outer /* inner */ done */ 4");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 5u);
    MM_CHECK_EQ(ts[0].integerValue(), 1);
    MM_CHECK_EQ(ts[1].integerValue(), 2);
    MM_CHECK_EQ(ts[2].integerValue(), 3);
    MM_CHECK_EQ(ts[3].integerValue(), 4);
    MM_CHECK(ts[4].is(TokenKind::EndOfFile));
}

MM_TEST(commentOnlyProducesEof) {
    LexOutput out("// nothing\n/* still nothing */");
    MM_CHECK_EQ(out.tokens.size(), 1u);
    MM_CHECK(out.tokens[0].is(TokenKind::EndOfFile));
}

MM_TEST(commentAroundKeywordBoundary) {
    LexOutput out("စတင်/* separated by comment */{");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 3u);
    MM_CHECK(ts[0].is(TokenKind::KwStart));
    MM_CHECK(ts[1].is(TokenKind::LeftBrace));
    MM_CHECK(ts[2].is(TokenKind::EndOfFile));
}

MM_TEST(redundantCompoundSyntax) {
    LexOutput out("a ; { } , ( ) [ ]");
    MM_CHECK(out.diags.diagnostics().empty());
    const auto& ts = out.tokens;
    MM_CHECK_EQ(ts.size(), 10u);
    MM_CHECK(ts[9].is(TokenKind::EndOfFile));
}

MM_TEST(emptyInputProducesEofToken) {
    LexOutput out("");
    MM_CHECK_EQ(out.tokens.size(), 1u);
    MM_CHECK(out.tokens[0].is(TokenKind::EndOfFile));
    MM_CHECK_EQ(out.tokens[0].begin.line, 1u);
    MM_CHECK_EQ(out.tokens[0].begin.column, 1u);
}