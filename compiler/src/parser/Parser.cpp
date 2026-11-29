#include "mmplus/parser/Parser.hpp"

namespace mmplus {
namespace {

// Operator sets per precedence level (docs/grammar.md).
constexpr TokenKind kOrOps[] = {TokenKind::PipePipe};
constexpr TokenKind kAndOps[] = {TokenKind::AmpersandAmpersand};
constexpr TokenKind kEqualityOps[] = {TokenKind::EqualEqual, TokenKind::BangEqual};
constexpr TokenKind kRelationalOps[] = {TokenKind::Less, TokenKind::LessEqual, TokenKind::Greater,
                                        TokenKind::GreaterEqual};
constexpr TokenKind kShiftOps[] = {TokenKind::ShiftLeft, TokenKind::ShiftRight};
constexpr TokenKind kAdditiveOps[] = {TokenKind::Plus, TokenKind::Minus};
constexpr TokenKind kMultiplicativeOps[] = {TokenKind::Star, TokenKind::Slash, TokenKind::Percent};

bool isOneOf(TokenKind kind, const TokenKind* ops, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i)
        if (ops[i] == kind) return true;
    return false;
}

}  // namespace

// ------------------------------------------------------------ token cursor --

bool Parser::isAtEnd() const { return peek().is(TokenKind::EndOfFile); }

const Token& Parser::peek(std::size_t ahead) const {
    const std::size_t i = index_ + ahead;
    return tokens_[i < tokens_.size() ? i : tokens_.size() - 1];
}

const Token& Parser::previous() const {
    return index_ == 0 ? tokens_[0] : tokens_[index_ - 1];
}

bool Parser::check(TokenKind kind) const { return peek().is(kind); }

bool Parser::match(TokenKind kind) {
    if (!check(kind)) return false;
    advance();
    return true;
}

const Token& Parser::advance() {
    if (!isAtEnd()) ++index_;
    return previous();
}

// --------------------------------------------------------- diagnostics / recovery

void Parser::errorAt(const Token& tok, std::string message, std::string code) {
    const std::size_t len = (tok.begin.line == tok.end.line && tok.end.column > tok.begin.column)
                                ? tok.end.column - tok.begin.column
                                : 1u;
    diags_.error(tok.begin, std::move(message), len, std::move(code));
}

void Parser::synchronize() {
    if (isAtEnd() || check(TokenKind::RightBrace)) return;
    advance();  // drop the offending token
    while (!isAtEnd()) {
        if (previous().is(TokenKind::Semi)) return;
        switch (peek().kind) {
            case TokenKind::RightBrace:
            case TokenKind::KwStart:
            case TokenKind::KwPrint:
            case TokenKind::KwReturn:
            case TokenKind::EndOfFile:
                return;
            default:
                break;
        }
        advance();
    }
}

// ------------------------------------------------------------ program / block

std::unique_ptr<ProgramNode> Parser::parseProgram() {
    auto program = std::make_unique<ProgramNode>();
    program->span.begin = peek().begin;
    while (!isAtEnd()) {
        if (check(TokenKind::KwStart)) {
            advance();
            auto start = parseStartBlock();
            if (start) program->starts.push_back(std::move(start));
        } else {
            errorAt(peek(), "expected 'စတင်' to start a program block", "MM-PAR-0001");
            const std::size_t before = index_;
            synchronize();
            // Guarantee forward progress even when a stray '}' stopped resync.
            if (index_ == before && !isAtEnd()) advance();
        }
    }
    program->span.end = previous().end;
    return program;
}

std::unique_ptr<StartNode> Parser::parseStartBlock() {
    const Token& startTok = previous();  // KwStart already consumed
    if (!check(TokenKind::LeftBrace)) {
        errorAt(peek(), "expected '{' to open the start block", "MM-PAR-0006");
        synchronize();
        match(TokenKind::RightBrace);  // swallow a stray closer left by recovery
        return nullptr;
    }
    auto body = parseBlock();
    auto start = std::make_unique<StartNode>();
    start->body = std::move(body);
    start->span.begin = startTok.begin;
    start->span.end = start->body->span.end;
    return start;
}

std::unique_ptr<BlockStmt> Parser::parseBlock() {
    const Token& open = advance();  // '{'
    auto block = std::make_unique<BlockStmt>();
    block->span.begin = open.begin;
    while (!check(TokenKind::RightBrace) && !isAtEnd()) {
        auto stmt = parseStatement();
        if (stmt) {
            block->statements.push_back(std::move(stmt));
        } else {
            synchronize();
        }
    }
    if (!match(TokenKind::RightBrace)) {
        errorAt(peek(), "expected '}' to close the block", "MM-PAR-0007");
    }
    block->span.end = previous().end;
    return block;
}

// ---------------------------------------------------------------- statements

std::unique_ptr<Stmt> Parser::parseStatement() {
    if (check(TokenKind::KwPrint)) return parsePrintStatement();
    if (check(TokenKind::KwReturn)) return parseReturnStatement();
    if (check(TokenKind::Identifier)) {
        const TokenKind next = peek(1).kind;
        if (next == TokenKind::Equal || next == TokenKind::PlusEqual ||
            next == TokenKind::MinusEqual || next == TokenKind::StarEqual ||
            next == TokenKind::SlashEqual || next == TokenKind::PercentEqual)
            return parseAssignStatement();
    }
    return parseExpressionStatement();
}

std::unique_ptr<Stmt> Parser::parsePrintStatement() {
    const Token kw = advance();  // ၎င်း
    if (!match(TokenKind::LeftParen)) {
        errorAt(peek(), "expected '(' after '၎င်း'", "MM-PAR-0002");
        return nullptr;
    }
    auto argument = parseExpr();
    if (!argument) return nullptr;
    if (!match(TokenKind::RightParen)) errorAt(peek(), "expected ')'", "MM-PAR-0003");
    if (!match(TokenKind::Semi)) errorAt(peek(), "expected ';'", "MM-PAR-0004");

    auto stmt = std::make_unique<PrintStmt>();
    stmt->argument = std::move(argument);
    stmt->span.begin = kw.begin;
    stmt->span.end = previous().end;
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseReturnStatement() {
    const Token kw = advance();  // ပြန်ပြ
    std::unique_ptr<Expr> value;
    if (!peek().is(TokenKind::Semi) && !peek().is(TokenKind::RightBrace) &&
        !peek().is(TokenKind::EndOfFile)) {
        value = parseExpr();
        if (!value) return nullptr;
    }
    if (!match(TokenKind::Semi)) errorAt(peek(), "expected ';'", "MM-PAR-0004");

    auto stmt = std::make_unique<ReturnStmt>();
    stmt->value = std::move(value);
    stmt->span.begin = kw.begin;
    stmt->span.end = previous().end;
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseAssignStatement() {
    const Token nameTok = advance();  // identifier
    const Token opTok = advance();    // assignment operator
    auto value = parseExpr();
    if (!value) return nullptr;
    if (!match(TokenKind::Semi)) errorAt(peek(), "expected ';'", "MM-PAR-0004");

    auto stmt = std::make_unique<AssignStmt>();
    stmt->name = std::string(nameTok.lexeme);
    stmt->op = opTok.kind;
    stmt->value = std::move(value);
    stmt->span.begin = nameTok.begin;
    stmt->span.end = previous().end;
    return stmt;
}

std::unique_ptr<Stmt> Parser::parseExpressionStatement() {
    const SourceLocation begin = peek().begin;
    auto expr = parseExpr();
    if (!expr) return nullptr;
    if (!match(TokenKind::Semi)) errorAt(peek(), "expected ';'", "MM-PAR-0004");

    auto stmt = std::make_unique<ExprStmt>();
    stmt->expr = std::move(expr);
    stmt->span.begin = begin;
    stmt->span.end = previous().end;
    return stmt;
}

// --------------------------------------------------------------- expressions

// expr = ternary
std::unique_ptr<Expr> Parser::parseExpr() { return parseTernary(); }

std::unique_ptr<Expr> Parser::parseTernary() {
    auto condition = parseOr();
    if (!condition) return nullptr;
    if (!match(TokenKind::Question)) return condition;

    auto thenExpr = parseExpr();
    if (!thenExpr) return nullptr;
    if (!match(TokenKind::Colon)) {
        errorAt(peek(), "expected ':' in ternary expression", "MM-PAR-0009");
        return nullptr;
    }
    auto elseExpr = parseExpr();
    if (!elseExpr) return nullptr;

    auto ternary = std::make_unique<TernaryExpr>();
    ternary->condition = std::move(condition);
    ternary->thenExpr = std::move(thenExpr);
    ternary->elseExpr = std::move(elseExpr);
    ternary->span.begin = ternary->condition->span.begin;
    ternary->span.end = previous().end;
    return ternary;
}

std::unique_ptr<Expr> Parser::parseBinaryChain(ExprParseFn parseOperand, const TokenKind* ops,
                                               std::size_t nOps) {
    std::unique_ptr<Expr> lhs = (this->*parseOperand)();
    while (lhs && isOneOf(peek().kind, ops, nOps)) {
        const Token op = advance();
        std::unique_ptr<Expr> rhs = (this->*parseOperand)();
        if (!rhs) return nullptr;

        auto binary = std::make_unique<BinaryExpr>();
        binary->op = op.kind;
        binary->lhs = std::move(lhs);
        binary->rhs = std::move(rhs);
        binary->span.begin = binary->lhs->span.begin;
        binary->span.end = previous().end;
        lhs = std::move(binary);
    }
    return lhs;
}

std::unique_ptr<Expr> Parser::parseOr() {
    return parseBinaryChain(&Parser::parseAnd, kOrOps, 1);
}

std::unique_ptr<Expr> Parser::parseAnd() {
    return parseBinaryChain(&Parser::parseEquality, kAndOps, 1);
}

std::unique_ptr<Expr> Parser::parseEquality() {
    return parseBinaryChain(&Parser::parseRelational, kEqualityOps, 2);
}

std::unique_ptr<Expr> Parser::parseRelational() {
    return parseBinaryChain(&Parser::parseShift, kRelationalOps, 4);
}

std::unique_ptr<Expr> Parser::parseShift() {
    return parseBinaryChain(&Parser::parseAdditive, kShiftOps, 2);
}

std::unique_ptr<Expr> Parser::parseAdditive() {
    return parseBinaryChain(&Parser::parseMultiplicative, kAdditiveOps, 2);
}

std::unique_ptr<Expr> Parser::parseMultiplicative() {
    return parseBinaryChain(&Parser::parseUnary, kMultiplicativeOps, 3);
}

std::unique_ptr<Expr> Parser::parseUnary() {
    const TokenKind k = peek().kind;
    if (k == TokenKind::Bang || k == TokenKind::Minus || k == TokenKind::Tilde ||
        k == TokenKind::PlusPlus || k == TokenKind::MinusMinus) {
        const Token op = advance();
        auto operand = parseUnary();
        if (!operand) return nullptr;

        auto unary = std::make_unique<UnaryExpr>();
        unary->op = op.kind;
        unary->operand = std::move(operand);
        unary->span.begin = op.begin;
        unary->span.end = previous().end;
        return unary;
    }
    return parsePostfix();
}

std::unique_ptr<Expr> Parser::parsePostfix() {
    std::unique_ptr<Expr> operand = parsePrimary();
    while (operand && (peek().is(TokenKind::PlusPlus) || peek().is(TokenKind::MinusMinus))) {
        const Token op = advance();
        const SourceLocation begin = operand->span.begin;

        auto postfix = std::make_unique<PostfixExpr>();
        postfix->op = op.kind;
        postfix->operand = std::move(operand);
        postfix->span.begin = begin;
        postfix->span.end = previous().end;
        operand = std::move(postfix);
    }
    return operand;
}

std::unique_ptr<Expr> Parser::parsePrimary() {
    const Token& tok = peek();
    switch (tok.kind) {
        case TokenKind::IntegerLiteral: {
            auto lit = std::make_unique<IntLit>();
            lit->value = tok.integerValue();
            lit->span.begin = tok.begin;
            lit->span.end = tok.end;
            advance();
            return lit;
        }
        case TokenKind::FloatLiteral: {
            auto lit = std::make_unique<FloatLit>();
            lit->value = tok.floatValue();
            lit->span.begin = tok.begin;
            lit->span.end = tok.end;
            advance();
            return lit;
        }
        case TokenKind::StringLiteral: {
            auto lit = std::make_unique<StringLit>();
            if (const std::string* value = tok.stringValue()) lit->value = *value;
            lit->span.begin = tok.begin;
            lit->span.end = tok.end;
            advance();
            return lit;
        }
        case TokenKind::Identifier: {
            auto id = std::make_unique<IdentExpr>();
            id->name = std::string(tok.lexeme);
            id->span.begin = tok.begin;
            id->span.end = tok.end;
            advance();
            return id;
        }
        case TokenKind::LeftParen: {
            const SourceLocation begin = tok.begin;
            advance();  // '('
            auto inner = parseExpr();
            if (!inner) return nullptr;
            if (!match(TokenKind::RightParen)) errorAt(peek(), "expected ')'", "MM-PAR-0003");

            auto paren = std::make_unique<ParenExpr>();
            paren->inner = std::move(inner);
            paren->span.begin = begin;
            paren->span.end = previous().end;
            return paren;
        }
        case TokenKind::LeftBracket: {
            const SourceLocation begin = tok.begin;
            advance();  // '['
            auto list = std::make_unique<ListLit>();
            list->span.begin = begin;
            if (!check(TokenKind::RightBracket)) {
                for (;;) {
                    auto element = parseExpr();
                    if (!element) return nullptr;
                    list->elements.push_back(std::move(element));
                    if (!match(TokenKind::Comma)) break;
                }
            }
            if (!match(TokenKind::RightBracket)) errorAt(peek(), "expected ']'", "MM-PAR-0008");
            list->span.end = previous().end;
            return list;
        }
        default:
            errorAt(tok, "expected expression", "MM-PAR-0005");
            return nullptr;
    }
}

// ---------------------------------------------------------------------- API

std::unique_ptr<ProgramNode> parse(const std::vector<Token>& tokens, DiagnosticEngine& diags) {
    return Parser(tokens, diags).parseProgram();
}

}  // namespace mmplus