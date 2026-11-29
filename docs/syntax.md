# Syntax

MM-Plus source files are **UTF-8**. This document defines the character model
and the token-level (lexical) syntax. The context-free grammar is in
docs/grammar.md.

## Canonical example

```mmplus
စတင် {
    ၎င်း("မင်္ဂလာပါ ကမ္ဘာကြီး!");
    ပြန်ပြ ၀;
}
```

## Character model

Non-ASCII handling is deliberately conservative; the lexer never guesses at
bytes it does not recognize.

- Sources must be valid UTF-8. Malformed sequences (stray continuation bytes,
  overlong encodings, UTF-16 surrogates, code points above `U+10FFFF`,
  truncated multi-byte sequences) produce a diagnostic; scanning resumes at the
  next byte.
- Columns count **Unicode code points**, not bytes. A tab advances to the next
  tab stop (tab width 8: column 1 -> 9, 9 -> 17, ...).
- **Identifiers**: ASCII letters, `_`, and the Myanmar block `U+1000`–`U+109F`
  (excluding the digit code points `U+1040`–`U+1049` at the start position),
  plus ASCII and Myanmar digits when continuing. No other scripts, emoji, or
  the Myanmar Extended blocks are treated as identifier characters in this
  version; such code points are reported as unexpected if they appear in code.
- **Digits**: ASCII `0`-`9` and Myanmar digits `၀`-`၉` (`U+1040`-`U+1049`).
  Myanmar digits map 1:1 onto Arabic values.

## Reserved words

| Keyword   | Meaning  | Token kind |
|-----------|----------|------------|
| `စတင်`    | Start    | `KwStart`  |
| `၎င်း`    | Print    | `KwPrint`  |
| `ပြန်ပြ`  | Return   | `KwReturn` |

Keywords are exact whole-lexeme matches: `စတင်း` (keyword + suffix) is an
ordinary identifier, not the keyword.

## Tokens

### Identifiers

`Identifier` — see the character model above.

### Literals

- **Integer**: one or more digits, e.g. `၀`, `123`, `1၂3`. Values are signed
  64-bit; out-of-range literals emit an error.
- **Float**: digits `.` digits with a digit after the point, e.g. `3.14`,
  `၁.၅`. A leading digit is required (`1.` is an integer `1` followed by a
  `.`; `.5` is `.` `5`).
- **String**: double-quoted, `"..."`. Supported escapes:

  | Escape     | Meaning                                  |
  |------------|------------------------------------------|
  | `\n`       | line feed                                |
  | `\t`       | horizontal tab                           |
  | `\r`       | carriage return                          |
  | `\0`       | NUL                                      |
  | `\"` `\\`  | literal quote / backslash                |
  | `\b` `\f` `\v` | backspace, form feed, vertical tab |
  | `\u{HHHH}` | code-point escape (1-6 hex digits)       |

  Strings may not span lines; an unclosed string or unknown escape is a
  diagnostic.

### Punctuation

`( ) { } [ ] ; , : . ?`

### Operators

`+ - * / %` · `= == != < <= > >=` · `!` · `&& || & | ^ ~` · `++ --`
· `+= -= *= /= %=` · `<< >>`

### Comments

- `//` to end of line.
- `/* ... */`, with nesting (`/* /* */ */` is one comment).
An unclosed block comment is a diagnostic.

## Whitespace

Spaces, tabs, newlines, carriage returns, vertical and form feeds separate
tokens but carry no meaning.

## Diagnostics

All malformed input is reported through `DiagnosticEngine` with a source
location and a caret underline, e.g.

```
example.m:3:5: error: [MM-LEX-0009] unexpected character '@' (U+40)
    3 | foo @ bar
      |     ^
```

Malformed UTF-8 anywhere in the input -- identifiers, string literals,
comments, or between tokens -- is rejected with `MM-LEX-0010` and a
human-readable reason (truncated sequence, bad continuation byte, overlong
encoding, surrogate, or out-of-range code point):

```
example.m:1:8: error: [MM-LEX-0010] invalid byte in UTF-8 sequence (continuation byte expected)
  1 | ၎င်း("a�b");
    |        ^
```

Scanning always recovers at the next byte, so a single bad sequence never
silently corrupts the rest of the token stream.

## Program structure

A source file is a sequence of **start blocks** (the current grammar has no
other function form). Each start block is `စတင်` followed by a block:

```
program        = { "စတင်" block } ;
block          = "{" { statement } "}" ;
```

Statements:

- `၎င်း` `(` expr `)` `;` - print
- `ပြန်ပြ` [ expr ] `;` - return (value optional)
- `identifier` assignOp expr `;` - assignment, where assignOp is one of
  `=` `+=` `-=` `*=` `/=` `%=`
- `expr ;` - expression statement

Expressions use these precedence levels (tightest binding last):

`? :` (ternary, right-assoc), `||`, `&&`, `==` `!=`, `<` `<=` `>` `>=`,
`<<` `>>`, `+` `-`, `*` `/` `%`, unary prefix `!` `-` `~` `++` `--`,
postfix `++` `--`, and primaries (literals, identifiers, `( expr )`,
`[ expr , ... ]`).

The parser (`docs/grammar.md`) reports syntax errors with `MM-PAR-` codes and
recovers at statement/block boundaries, so several errors can be reported from
one file.