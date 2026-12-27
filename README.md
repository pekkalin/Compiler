# Project Specification

This project implements a small programming language with its own
parser, AST, and interpreter.

For the full formal language specification (syntax in **EBNF** and
semantics), see:

👉 [SPECIFICATION.md](SPECIFICATION.md)

---

## Contents

- **parser/** — Parser and AST structures
- **tests/** — Unit tests
- **SPECIFICATION.md** — Formal grammar and semantics of the language
- **README.md** — Project overview

---

## Notes

- The language is defined in a minimal core; extensions may be added later.
- Specification includes built-in functions `print_int`, `print_bool`, and `read_int`.

---

## Example program

The program computes the Collatz sequence for the number `n` and prints all intermediate steps:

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

---

## CMake Quickstart

Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
```

### Run a program

```bash
./build/app examples/collatz.txt
```

The program's input (`read_int`) is read from stdin. Use `--ast` to print the
syntax tree as JSON instead of running the program:

```bash
./build/app --ast examples/collatz.txt
```

The exit code is 0 on success, 1 on a syntax, type or runtime error and 2 on wrong usage.

### Run the tests

```bash
ctest --test-dir build --output-on-failure
```

You can also run the test binaries directly:

```bash
./build/tests/unit_tests
./build/tests/type_checker_tests
./build/tests/interpreter_tests
```

---

## Using Homebrew Clang on macOS

If you want to use the Homebrew-installed LLVM/Clang instead of Apple Clang:

```bash
CC=/opt/homebrew/opt/llvm/bin/clang cmake -S . -B build
```

---

## Common commands

| Action             | Command                                        |
| ------------------ | ---------------------------------------------- |
| Configure project  | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug` |
| Build project      | `cmake --build build --parallel`               |
| Run program        | `./build/app examples/collatz.txt`             |
| Run all tests      | `ctest --test-dir build --output-on-failure`   |
| Run test binary    | `./build/tests/unit_tests`                     |
| Clean build folder | `rm -rf build`                                 |

---

## License

[MIT](LICENSE)
