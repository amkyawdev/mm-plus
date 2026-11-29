# Architecture

MM-Plus is a compiler for a Myanmar-script programming language. Source files
use the `.mp` extension and are UTF-8 encoded.

## Repository layout

```
mm-plus/
├── CMakeLists.txt
├── README.md
├── LICENSE                  Apache-2.0
├── compiler/
│   ├── include/mmplus/      Public headers under the `mmplus::` namespace
│   │   ├── lexer/           Token.hpp, Lexer.hpp, Utf8.hpp
│   │   ├── parser/          AST.hpp, Parser.hpp            (Phase 02)
│   │   ├── semantic/        SymbolTable.hpp, TypeChecker.hpp (Phase 03)
│   │   ├── codegen/         IRGenerator.hpp, LLVMCodegen.hpp (Phase 04)
│   │   ├── diagnostics/     Diagnostic.hpp
│   │   └── core/            Compiler.hpp                     (driver)
│   ├── src/                 One implementation file per module
│   └── main.cpp             Command-line driver
├── runtime/                 Runtime support (startup, memory, interop)
├── stdlib/                  Standard-library sources by module
├── tests/                   Test suites per phase
├── examples/                `.mp` sample programs
├── docs/                    This documentation
└── tools/                   formatter/, language-server/
```

## Compiler pipeline

The compiler is a classic multi-pass pipeline; each pass consumes the output
of the previous one and produces its own data structure plus diagnostics.

```
source bytes (UTF-8)
   │
   ▼
Lexer  ─────► tokens + diagnostics            Phase 01  (implemented)
   │
   ▼
Parser ─────► AST (syntax tree) + diagnostics Phase 02  (next)
   │
   ▼
Semantic ───► annotated AST + diagnostics     Phase 03
(TypeChecker / SymbolTable)
   │
   ▼
IRGenerator ─► intermediate representation    Phase 04a
   │
   ▼
LLVMCodegen ─► LLVM IR -> object/module       Phase 04b
   │
   ▼
(runtime + stdlib link)
```

### Phase 01 — Lexer (current)

Implemented in `compiler/src/lexer/Lexer.cpp`. Highlights:

- Full UTF-8 validation with on-the-fly recovery; malformed byte sequences are
  reported as diagnostics instead of being guessed at (see docs/syntax.md for
  the supported code-point model).
- Burmese keywords: `စတင်` (Start), `၎င်း` (Print), `ပြန်ပြ` (Return).
- Myanmar digits `၀`-`၉` in numeric literals, mixable with ASCII digits.
- Integer and floating-point literals, string literals with escape sequences
  (including `\u{...}` code-point escapes).
- Line comments (`//`), nesting block comments (`/* ... */`).
- Source locations (byte offset, 1-based line, 1-based column counted in code
  points) with caret-based diagnostics via
  `compiler/src/diagnostics/Diagnostic.cpp`.

## Cross-cutting concerns

- **Diagnostics**: every phase collects `Diagnostic`s in a shared
  `DiagnosticEngine`. The engine renders them with source context and a caret.
- **Unicode**: all text processing is byte-accurate. The lexer decodes UTF-8
  strictly, tracks columns in code points, and only classifies code points it
  is documented as supporting.
- **Versioning**: `compiler/main.cpp` exposes `--version`; CMake project
  version is kept in sync in CMakeLists.txt.