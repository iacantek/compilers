# C-Minus Compiler Project (2026 Fall)

A C implementation of a compiler front-end for the **C-Minus** language (from Kenneth C. Louden's *Compiler Construction: Principles and Practice*, Hanyang University Compiler Project). It covers the first three compiler phases—**Lexical Analysis**, **Syntax Analysis (AST construction)**, and **Semantic Analysis** (code generation is out of scope).

---

## Repository Structure

```text
COMPILERS/
├── README.md                                  # Project overview and usage guide
├── Project Overview.pdf                       # Course project specification slides
├── CMinus_Compiler_Exam_Questions_and_Answers.md  # Final exam study guide & Q&A bank
│
├── 1_Scanner_Makefile_Testcase/               # Phase 1: Lexical Analyzer (DFA + Flex)
│   ├── Makefile                               # Builds cminus_cimpl & cminus_lex
│   ├── globals.h, main.c, scan.h, scan.c, cminus.l, util.h, util.c
│   └── test.1.txt, test.2.txt, result.1.txt, result.2.txt
│
├── 2_Parser_Makefile_Testcase/                # Phase 2: Syntax Analyzer (Bison + AST)
│   ├── Makefile                               # Builds cminus_parser
│   ├── globals.h, main.c, scan.h, parse.h, cminus.l, cminus.y, util.h, util.c
│   └── test.1.txt, test.2.txt, result.1.txt, result.2.txt
│
├── 3_Semantic_Makefile_Testcase/
│   └── Semantic_Makefile_testcase/            # Phase 3: Semantic Analyzer (Symbol Table & Type Checker)
│       ├── Makefile                           # Builds cminus_semantic
│       ├── error_messages.c                   # Reference semantic error format strings
│       ├── globals.h, main.c, scan.h, parse.h, cminus.l, cminus.y, util.h, util.c
│       ├── symtab.h, symtab.c, analyze.h, analyze.c
│       └── test_1.cm..test_4.cm, result_1.txt..result_4.txt
│
└── compiler2026_project/
    ├── Dockerfile                             # Ubuntu 22.04 environment (gcc, flex, bison, libfl-dev)
    ├── skeleton.tar.gz                        # Original TINY compiler skeleton
    └── compiler_project/                      # Integrated final C-Minus compiler (all phases)
```

---

## Compiler Phases & Architecture

### 1. Lexical Analysis (Scanner)
Implemented in two equivalent ways sharing the `getToken()` interface (`scan.h`) and output formatter (`printToken()` in `util.c`):
- **Hand-coded DFA (`scan.c` -> `cminus_cimpl`):** Explicit state machine (`START`, `INEQ`, `INLT`, `INGT`, `INNE`, `INOVER`, `INCOMMENT`, `INCOMMENT_`, `INNUM`, `INID`, `DONE`) with 1-character lookahead/backtracking via `getNextChar()` and `ungetNextChar()`.
- **Flex Specification (`cminus.l` -> `cminus_lex`):** Regular-expression rules with `%x COMMENT` start condition for non-nested `/* ... */` block comments and `%option noyywrap`.

**C-Minus Lexical Rules:**
- **Reserved words (6):** `int`, `void`, `if`, `else`, `while`, `return` (lowercase)
- **Symbols (19):** `+`, `-`, `*`, `/`, `<`, `<=`, `>`, `>=`, `==`, `!=`, `=`, `;`, `,`, `(`, `)`, `[`, `]`, `{`, `}`
- **Identifiers & Numbers:** `ID = letter (letter | digit)*` (`[a-zA-Z]`), `NUM = digit+`
- **Comments:** C-style `/* ... */` only (no `//` single-line comments, no nested comments)

### 2. Syntax Analysis & AST Construction (Parser)
- **LALR(1) Parser (`cminus.y` -> `cminus_parser`):** Implements the 29-rule C-Minus context-free grammar using Bison/Yacc with `cminus.l` as the lexer (`yylex()`).
- **Conflict Resolution:** Resolves the dangling-else ambiguity (`selection_stmt`) with `%nonassoc IFX` / `%nonassoc ELSE` so `else` binds to the nearest `if` with **0 shift/reduce and 0 reduce/reduce conflicts**.
- **AST Representation (`TreeNode` in `globals.h`, `util.c`):** Uses up to `MAXCHILDREN = 3` child pointers for structural subtrees and a `sibling` pointer for lists (`declaration-list`, `param-list`, `local-declarations`, `statement-list`, `arg-list`).
- **Lookahead-Safe Attributes & Line Numbers:** `yylex()` in `cminus.y` stores `ID` names, `NUM` values, and token line numbers in `yylval`/`yylloc` at scan time so 1-token LR lookahead never overwrites `tokenString` or `lineno`. Line numbers follow the project rules:
  - Declarations/Parameters -> identifier (`ID`) line
  - Expressions/Assignments -> starting line
  - Statements (`compound`, `if`, `while`, `return`) -> ending line

### 3. Semantic Analysis (Symbol Table & Type Checker)
Implemented as a two-pass AST traversal in `symtab.c` and `analyze.c` (`cminus_semantic`):
- **Hierarchical Scoped Symbol Table (`symtab.c`):** Chained hash table (`SIZE = 211`, `SHIFT = 4`) per scope with `parent` links.
  - Global scope (`nestedLevel = 0`) pre-populated at line `0` with built-in functions `int input(void)` and `void output(int value)`.
  - Function scopes (`nestedLevel = 1`) share their scope with the function's outer `compound-stmt`; nested `compound-stmt` blocks create child scopes (`nestedLevel = 2+`) that support shadowing.
  - `st_lookup_excluding_parent()` checks redefinitions in the current scope; `st_lookup()` resolves references up the scope chain.
- **Pass 1 (`buildSymtab`):** Checks void-type variables/parameters, symbol redefinitions, and undeclared variable/function uses (implicitly inserting undeclared symbols with `Undetermined` type to prevent duplicate undeclared errors and enable Pass 2 checking). Prints `< Symbol Table >`, `< Functions >`, `< Global Symbols >`, and `< Scopes >` when `TraceAnalyze = TRUE`.
- **Pass 2 (`typeCheck`):** Enforces C-Minus type rules (`int` operands for arithmetic/relational ops, `int` conditions for `if`/`while`, `int` indices on `int[]` variables, matching parameter count/types on calls, matching return types, and `int`/`int[]` assignment without implicit conversion) and emits the exact error formats specified in `3_Semantic_Makefile_Testcase/Semantic_Makefile_testcase/error_messages.c`.

---

## Building and Running

### Recommended Environment (Docker / Ubuntu 22.04)
Build and launch the course container from `compiler2026_project/`:
```bash
docker build -t cs-compiler-hw:1.0 ./compiler2026_project
docker run --name compiler2026 --rm -it -v "$PWD":/work -w /work cs-compiler-hw:1.0
```

Inside the container, each phase builds with `make` using its provided `Makefile`:

1. **Phase 1 (Scanner):**
   ```bash
   cd 1_Scanner_Makefile_Testcase
   make
   ./cminus_cimpl ./test.1.txt
   ./cminus_lex ./test.1.txt
   ```
2. **Phase 2 (Parser):**
   ```bash
   cd 2_Parser_Makefile_Testcase
   make
   ./cminus_parser ./test.1.txt
   ```
3. **Phase 3 (Semantic Analyzer):**
   ```bash
   cd 3_Semantic_Makefile_Testcase/Semantic_Makefile_testcase
   make
   ./cminus_semantic ./test_1.cm
   ```
   *(You can also build the integrated compiler directly inside `compiler2026_project/compiler_project/` with `make`.)*

> **Note for native macOS builds:** The provided grading `Makefile`s link against `-lfl` (Linux Flex library) and invoke `yacc`. On macOS, use `bison -y -d -v cminus.y` and omit `-lfl` (`cminus.l` already includes `%option noyywrap`), or run inside the Ubuntu Docker container.

---

## Exam Preparation

See [`CMinus_Compiler_Exam_Questions_and_Answers.md`](CMinus_Compiler_Exam_Questions_and_Answers.md) for a comprehensive study guide with 36 practice questions and detailed answers covering MCQs, True/False, conceptual design, DFA/LALR(1) conflict resolution, output tracing, and debugging exercises.
