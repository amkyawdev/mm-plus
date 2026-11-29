# Grammar (EBNF)

Status: the **lexer** (Phase 01) is implemented; the parser (Phase 02) has not
landed yet. The grammar below therefore reflects the lexical layer precisely
and sketches the planned context-free structure for the phases to come. It will
be made authoritative when the parser is implemented.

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

## Planned context-free grammar (Phase 02+, not yet authoritative)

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

The parser phase will refine this grammar and update this file so that it
stays authoritative.