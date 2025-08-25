# Project Specification

This project implements a small programming language with its own
parser, AST, and interpreter.

For the full formal language specification (syntax in **EBNF** and
semantics), see:

👉 [SPECIFICATION.md](SPECIFICATION.md)

---

## Contents

- **parser/** -- Parser and AST structures
- **tests/** -- Unit tests
- **SPECIFICATION.md** -- Formal grammar and semantics of the language
- **README.md** -- Project overview

---

## Notes

- The language is defined in a minimal core; extensions may be added
  later.
- Specification includes built-in functions `print_int`, `print_bool`,
  and `read_int`.

## Example program

The program computes the Collatz sequence for the number n and prints all intermediate steps:

```plaintext
var n: Int = read_int();
print_int(n);
while n > 1 do {
    if n % 2 == 0 then {
        n = n / 2;
    } else {
        n = 3*n + 1;
    }
    print_int(n);
}
```
