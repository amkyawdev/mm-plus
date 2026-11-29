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

## Usage

```sh
mmplus <file.mp>            # tokenize and print the token stream
mmplus lex <file.mp>        # same (explicit action)
mmplus --version
mmplus --help
```

`parse`, `check`, and `codegen` are accepted as action words but report that
those phases are not implemented yet.

Exit codes: `0` success, `1` lexer errors were reported, `2` usage/IO errors.

Token output on `examples/hello.mp`:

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
| 02     | Parser (tokens -> AST)                   | Next        |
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