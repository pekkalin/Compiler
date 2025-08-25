# Language Specification

This document describes the base language used in the project. It is
intended as a compact reference for implementers. It specifies syntax
(in EBNF form) and semantics, but does not cover extensions added later
in the project.

------------------------------------------------------------------------

## 1. Syntax

The following grammar uses **EBNF** notation: - `[]` = optional - `{}` =
zero or more repetitions

``` ebnf
Program        ::= Expression [ ";" ]

Expression     ::= Literal
                 | Identifier
                 | UnaryExpr
                 | BinaryExpr
                 | ParenExpr
                 | Block
                 | VarDecl
                 | IfExpr
                 | WhileExpr
                 | FunctionCall

Literal        ::= IntegerLiteral | BooleanLiteral
IntegerLiteral ::= Digit { Digit }
BooleanLiteral ::= "true" | "false"

Identifier     ::= Letter { Letter | Digit | "_" }

UnaryExpr      ::= ("-" | "not") Expression

BinaryExpr     ::= Expression BinaryOp Expression
BinaryOp       ::= "+" | "-" | "*" | "/" | "%"
                 | "==" | "!=" | "<" | "<=" | ">" | ">="
                 | "and" | "or" | "="

ParenExpr      ::= "(" Expression ")"

Block          ::= "{" { Expression ";" } [ Expression [ ";" ] ] "}"

VarDecl        ::= "var" Identifier [ ":" Type ] "=" Expression
Type           ::= "Int" | "Bool" | "Unit"

IfExpr         ::= "if" Expression "then" Expression [ "else" Expression ]

WhileExpr      ::= "while" Expression "do" Expression

FunctionCall   ::= Identifier "(" [ Expression { "," Expression } ] ")"

Digit          ::= "0" | "1" | ... | "9"
Letter         ::= "a" | ... | "z" | "A" | ... | "Z"
```

### Operator Precedence

Operators are ordered from lowest to highest precedence: 1. `=`
(right-associative) 2. `or` 3. `and` 4. `==`, `!=` 5. `<`, `<=`, `>`,
`>=` 6. `+`, `-` 7. `*`, `/`, `%` 8. Unary `-`, `not` 9. All other
constructs (literals, identifiers, function calls, if, while, var,
blocks, parentheses)

------------------------------------------------------------------------

## 2. Semantics

### Values

-   64-bit signed integers
-   Boolean `true` / `false`
-   Built-in functions (`print_int`, `print_bool`, `read_int`)
-   The special value `unit` (no meaningful value)

### Context

Evaluation occurs in a **context** consisting of: - Locals: a map of
identifiers to values - Optional parent context

Lookup proceeds from the current context outward to parents.

### Expression Evaluation

-   **Literals**: return their value.
-   **Identifier**: look up in context.
-   **Unary `-`**: negate integer; fail otherwise.
-   **Unary `not`**: negate boolean; fail otherwise.
-   **Assignment `=`**: left must be identifier; update nearest context
    where defined; return right-hand value.
-   **Binary ops** (`+`, `-`, `*`, etc.): evaluate both operands; apply
    operator.
-   **Logical and/or**: short-circuit evaluation.
-   **Block `{ ... }`**: create child context; evaluate each expression;
    return last expression's value (or `unit` if trailing `;`).
-   **Var declaration `var ID = E`**: add new local; initialize with
    value of `E`; return `unit`.
-   **If**: evaluate condition; execute branch accordingly; in `if-then`
    form, return `unit`.
-   **While**: repeatedly evaluate as long as condition is `true`;
    return `unit` when finished.
-   **Function call**: evaluate callee and arguments; call with argument
    values; return result.

### Program Execution

The program consists of a single top-level expression, evaluated in an
initial context with built-in functions available.

------------------------------------------------------------------------

## 3. Built-in Functions

-   `print_int(x: Int)`: prints integer + newline.
-   `print_bool(x: Bool)`: prints `true` or `false` + newline.
-   `read_int()`: reads line from input, parses as integer.

------------------------------------------------------------------------

## 4. Notes

-   Arbitrary whitespace is allowed between tokens.
-   Line comments: `#` or `//` until end of line.
-   This specification does not include type-checking rules.

------------------------------------------------------------------------

*End of Specification*
