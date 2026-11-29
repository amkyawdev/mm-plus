# mm-plus
Myanmar Programming language (MM-Plus)

A compiler for a Burmese (Myanmar) script programming language. Source files
use the **`.m`** extension and are UTF-8 encoded.

```mmplus
စတင် {
    ၎င်း("မင်္ဂလာပါ ကမ္ဘာကြီး!");
    ပြန်ပြ ၀;
}
```

## Status

Phase 01 (**lexer + diagnostics**) and Phase 02 (**parser + AST**) are
implemented and tested. Semantic analysis, codegen, runtime, and stdlib are
planned and tracked in [docs/compiler.md](docs/compiler.md).

Implemented so far:

- UTF-8 validation with on-the-fly error recovery
- Burmese keywords: `စတင်` (Start), `၎င်း` (Print), `ပြန်ပြ` (Return)
- Myanmar digits `၀`-`၉` (mixable with ASCII digits) in numeric literals
- Integer / float / string literals, `\u{...}` code-point escapes
- `//` line comments and nesting `/* ... */` block comments
- Punctuation, operators, source locations, caret diagnostics
- Recursive-descent parser over the token stream (documented precedence),
  a memory-safe AST, `MM-PAR-` syntax diagnostics, and panic-mode recovery

## Building

Requirements: CMake >= 3.16 and a C++20 compiler.

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

Produces `build/mmplus` (the driver), `build/mmplus_lexer_tests`, and
`build/mmplus_parser_tests`.

## Usage

```sh
mmplus examples/hello.m        # tokenize and print tokens
mmplus parse examples/hello.m  # parse and print the AST
mmplus --help
```

## Documentation

- [docs/architecture.md](docs/architecture.md) — pipeline and layout
- [docs/syntax.md](docs/syntax.md) — character model and tokens
- [docs/grammar.md](docs/grammar.md) — EBNF grammar
- [docs/compiler.md](docs/compiler.md) — build, usage, phase status
- [docs/standard-library.md](docs/standard-library.md) — stdlib plan

## License

Apache-2.0 (see [LICENSE](LICENSE)). 
