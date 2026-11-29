# Grammar (EBNF)

Status: the **lexer** (Phase 01) and the **parser** (Phase 02) are implemented.
The lexical grammar below is the source of truth for the tokenizer; the
context-free grammar is the source of truth for the recursive-descent parser
(`compiler/src/parser/Parser.cpp`), including operator precedence and
associativity.

## Lexical grammar (implemented)

```
digit          = "0".."9" | "၀".."၉" ;          (* U+1040..U+1049 map to 0..9 *)
identifier     = ( idStart { idContinue } ) ;
idStart        = Unicode letter (ASCII) | "_" | Myanmar-block non-digit ;
idContinue     = idStart | digit ;
integer        = digit { digit } ;
float          = digit { digit } "." digit { digit } ;
string         = '"' { stringChar } '"' ;
stringChar     = escape | <any valid code point except '"' and '\n'> ;
escape         = "\" ( "n" | "t" | "r" | "0" | '"' | "\" | "b" | "f" | "v"
                      | "u" "{" hex { hex } "}" ) ;
punct          = "(" | ")" | "{" | "}" | "[" | "]" | ";" | "," | ":" | "." | "?" ;
operator       = "+" | "-" | "*" | "/" | "%" | "=" | "!" | "<" | ">" | "&" | "|"
               | "^" | "~" | "==" | "!=" | "<=" | ">=" | "&&" | "||" | "++" | "--"
               | "+=" | "-=" | "*=" | "/=" | "%=" | "<<" | ">>" ;
lineComment    = "//" { <any code point except '\n'> } ;
blockComment   = "/*" { sc } "*/" ;
sc             = <any code point except "/*" or "*/"> | blockComment ;  (* nesting *)
ws             = " " | "\t" | "\n" | "\r" | "\v" | "\f" ;
token          = identifier | integer | float | string | punct | operator
               | keyword ;
keyword        = "စတင်" | "၎င်း" | "ပြန်ပြ" ;
```

## Context-free grammar (implemented)

```
program        = { functionDef } ;
functionDef    = "စတင်" block ;                        (* the entry point *)
block          = "{" { statement } "}" ;

statement      = varDecl | assign | print | ret | exprStmt ;
varDecl        = identifier "=" expr ";" ;             (* pending design *)
assign         = identifier assignOp expr ";" ;
print          = "၎င်း" "(" expr ")" ";" ;
ret            = "ပြန်ပြ" [ expr ] ";" ;
exprStmt       = expr ";" ;

expr           = ternary ;
ternary        = orExpr [ "?" expr ":" expr ] ;
orExpr         = andExpr { "||" andExpr } ;
andExpr        = eqExpr { "&&" eqExpr } ;
eqExpr         = relExpr { ("==" | "!=") relExpr } ;
relExpr        = shiftExpr { ("<" | "<=" | ">" | ">=") shiftExpr } ;
shiftExpr      = addExpr { ("<<" | ">>") addExpr } ;
addExpr        = mulExpr { ("+" | "-") mulExpr } ;
mulExpr        = unary { ("*" | "/" | "%") unary } ;
unary          = ("!" | "-" | "~" | "++" | "--") unary | postfix ;
postfix        = primary { ("+" "+" | "-" "-") } ;
primary        = integer | float | string | identifier
               | "(" expr ")" | "[" { expr "," } "]" ;
```

The grammar above is authoritative. The parser maps it to the AST defined in
`compiler/include/mmplus/parser/AST.hpp` (program -> start blocks -> blocks of
statements -> expressions):

| Grammar rule            | AST node             |
|-------------------------|----------------------|
| `program`               | `ProgramNode`        |
| `functionDef`           | `StartNode`          |
| `block`                 | `BlockStmt`          |
| `print`                 | `PrintStmt`          |
| `ret`                   | `ReturnStmt`         |
| `varDecl` / `assign`    | `AssignStmt`         |
| `exprStmt`              | `ExprStmt`           |
| literal / identifier    | `IntLit`, `FloatLit`, `StringLit`, `IdentExpr` |
| `"(" expr ")"`          | `ParenExpr`          |
| unary / postfix         | `UnaryExpr`, `PostfixExpr` |
| binary operators        | `BinaryExpr` (left-associative) |
| ternary                 | `TernaryExpr` (right-associative) |
| `"[" { expr "," } "]"`  | `ListLit`            |

All binary operators are left-associative; the ternary `? :` and prefix unary
operators are right-associative. Syntax errors are reported with `MM-PAR-`
codes and the parser recovers at statement/block boundaries so a single error
does not hide later ones.