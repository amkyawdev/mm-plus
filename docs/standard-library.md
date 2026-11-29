# Standard Library

The standard library lives under `stdlib/`, one directory per module. Each
module will ship its functions as `.mp` sources plus, where needed, runtime
support. The language is still at the lexer stage, so nothing is implemented
yet; this page is the design plan.

## Modules

### `core`
Language primitives and constants shared by everything else: type predicates
(`ဟုတ်လား`? pending keyword design), constants like integer limits, identity
and conversion helpers.

### `math`
Numeric helpers:

- `min`, `max`, `abs`
- `floor`, `ceil`, `round`
- `sqrt`, `pow`, `mod`

### `string`
String operations:

- length, concatenation, substring
- case conversion
- split / join
- numeric formatting (including Myanmar digit output)

### `collections`
List and map helpers modeled on the language's eventual built-in collection
types: create, push/pop, get/set, contains, size, sort.

### `io`
Input/output primitives:

- `၎င်း` is the language keyword for `Print`; `io/` will add `printLine`,
  `readLine`, and formatted output helpers.

### `filesystem`
File and path helpers: open/read/write/close, path joining, existence checks.

## Language bindings

Function names and signatures will be defined once the parser and semantic
phases settle the declaration syntax. Each module will then be documented here
with its exported names, parameter types, and return types.