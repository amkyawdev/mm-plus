# Compiler

## Building

Requirements:

- CMake >= 3.16
- A C++20 compiler (GCC 11+, Clang 14+, or MSVC)
- Ninja or Make

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```

The build produces:

- `build/mmplus`            the command-line driver
- `build/mmplus_lexer_tests` the Phase 01 test suite
- `build/mmplus_parser_tests` the Phase 02 test suite

## Usage

```sh
mmplus <file.m>             # tokenize and print the token stream
mmplus lex <file.m>         # same (explicit action)
mmplus parse <file.m>       # parse and print the AST
mmplus --version
mmplus --help
```

A bare `-` reads the source from stdin. `check` and `codegen` are accepted as
action words but report that those phases are not implemented yet.

Exit codes: `0` success, `1` lexer/parser errors were reported, `2` usage/IO
errors.

Token output on `examples/hello.m`:

```text
KwStart 'စတင်' @1:1..1:4
LeftBrace '{' @1:5
KwPrint '၎င်း' @2:2..2:5
...
```

## Phase status

| Phase  | Description                              | Status      |
|--------|------------------------------------------|-------------|
| 01     | Lexer + diagnostics                      | Implemented |
| 02     | Parser + AST                             | Implemented |
| 03     | Semantic analysis / type checking        | Planned     |
| 04a    | IR generation                            | Planned     |
| 04b    | LLVM code generation                     | Planned     |
| 05     | Runtime + stdlib integration             | Planned     |

## Running the test suite

Tests are dependency-free (a tiny header-only harness in `tests/`). To run
just the lexer tests:

```sh
ctest --test-dir build -R lexer --output-on-failure
```