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
Program        ::= ExprList

ExprList       ::= [ Expression { Separator Expression } [ ";" ] ]
Separator      ::= ";" | (* nothing, if the previous expression ends in "}" *)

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

Identifier     ::= ( Letter | "_" ) { Letter | Digit | "_" }

UnaryExpr      ::= ("-" | "not") Expression

BinaryExpr     ::= Expression BinaryOp Expression
BinaryOp       ::= "+" | "-" | "*" | "/" | "%"
                 | "==" | "!=" | "<" | "<=" | ">" | ">="
                 | "and" | "or" | "="

ParenExpr      ::= "(" Expression ")"

Block          ::= "{" ExprList "}"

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
    return last expression's value (or `unit` if empty or trailing `;`).
-   **Var declaration `var ID = E`**: add new local; initialize with
    value of `E`; return `unit`.
-   **If**: evaluate condition; execute branch accordingly; in `if-then`
    form, return `unit`.
-   **While**: repeatedly evaluate as long as condition is `true`;
    return `unit` when finished.
-   **Function call**: evaluate callee and arguments; call with argument
    values; return result.

### Program Execution

The top-level expressions are evaluated in order like the contents of a
block, with the built-in functions available in the parent context.

------------------------------------------------------------------------

## 3. Built-in Functions

-   `print_int(x: Int)`: prints integer + newline.
-   `print_bool(x: Bool)`: prints `true` or `false` + newline.
-   `read_int()`: reads line from input, parses as integer.

------------------------------------------------------------------------

## 4. Type Checking

The program is type-checked after parsing. If it has a type error, it is
not run.

The types are `Int`, `Bool` and `Unit`. Every expression has exactly one
type:

| Expression              | Requirements                              | Type                                                            |
| ----------------------- | ----------------------------------------- | --------------------------------------------------------------- |
| integer literal         |                                           | `Int`                                                           |
| `true`, `false`         |                                           | `Bool`                                                          |
| identifier              | declared variable                         | type of the variable                                            |
| `-a`                    | `a: Int`                                  | `Int`                                                           |
| `not a`                 | `a: Bool`                                 | `Bool`                                                          |
| `+`, `-`, `*`, `/`, `%` | both operands `Int`                       | `Int`                                                           |
| `<`, `<=`, `>`, `>=`    | both operands `Int`                       | `Bool`                                                          |
| `==`, `!=`              | operands have the same type               | `Bool`                                                          |
| `and`, `or`             | both operands `Bool`                      | `Bool`                                                          |
| `x = e`                 | `e` has the type of `x`                   | type of `x`                                                     |
| `var x = e`             |                                           | `Unit`                                                          |
| `var x: T = e`          | `e: T`                                    | `Unit`                                                          |
| `if c then a`           | `c: Bool`                                 | `Unit`                                                          |
| `if c then a else b`    | `c: Bool`; `a` and `b` have the same type | type of `a`                                                     |
| `while c do a`          | `c: Bool`                                 | `Unit`                                                          |
| block                   |                                           | type of its last expression, or `Unit` if empty or trailing `;` |
| function call           | arguments match the parameters            | return type                                                     |

-   A variable gets its type from its declaration, and the type never
    changes. The variable is visible after its declaration until the end
    of the enclosing block.
-   Declaring the same name twice in one block is an error. An inner
    block may redeclare a name from an outer one.
-   The branches of `if` and the body of `while` are always blocks of
    their own, even without braces.
-   A function name can only be called, not used as a value.

The built-in functions have the types:

-   `print_int(Int): Unit`
-   `print_bool(Bool): Unit`
-   `read_int(): Int`

------------------------------------------------------------------------

## 5. Notes

-   Arbitrary whitespace is allowed between tokens.
-   Line comments: `#` or `//` until end of line.

------------------------------------------------------------------------

*End of Specification*
