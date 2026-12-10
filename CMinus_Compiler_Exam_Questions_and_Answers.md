# C-Minus Compiler Project & First-Half Theory — Comprehensive Final Exam Study Guide & Question Bank

> **Unified Exam Coverage:** Bridges all **first-half lecture materials** (`00. Intro`, `01. Instruction Set Architecture & Compiler Basics`, `02. Lexical Analysis`, `03. Syntax Analysis - 1`, `04. Syntax Analysis - 2`, `05. Semantic Analysis`) directly with all three phases of the **2026 Fall C-Minus Compiler Project**:
>
> 1. **Lexical Analysis** (`scan.c` hand-coded DFA & `cminus.l` Flex)
> 2. **Syntax Analysis & AST Construction** (`cminus.y` Bison/LALR(1), `globals.h`, `util.c`)
> 3. **Semantic Analysis** (`symtab.c` hierarchical symbol table & `analyze.c` two-pass scope/type checker)

---

## Table of Contents

0. [First-Half Lectures ↔ C-Minus Project Concept Map](#0-first-half-lectures--c-minus-project-concept-map)
1. [Part A: Multiple-Choice Questions (MCQs) (Q1–Q18)](#part-a-multiple-choice-questions-mcqs)
2. [Part B: True / False with Justifications (Q19–Q32)](#part-b-true--false-with-justifications)
3. [Part C: Short-Answer Conceptual & Design Questions (Q33–Q40)](#part-c-short-answer-conceptual--design-questions)
4. [Part D: Automata, Grammar, LL(1) & LR/LALR(1) Worked Problems (Q41–Q48)](#part-d-automata-grammar-ll1--lrlalr1-worked-problems)
5. [Part E: Code-Tracing, Formal Type Proofs & Output Prediction (Q49–Q55)](#part-e-code-tracing-formal-type-proofs--output-prediction)
6. [Part F: Debugging, Architecture & Extension Questions (Q56–Q61)](#part-f-debugging-architecture--extension-questions)

---

## 0. First-Half Lectures ↔ C-Minus Project Concept Map

Use this quick-reference matrix to connect any theoretical concept from Lectures 00–05 to its exact realization in our C-Minus compiler codebase.

| Lecture Deck                              | Core First-Half Theory Concepts                                                                                                                                                                                                                                                                                                                                                                                                                                                                                          | Direct Connection to C-Minus Project                                                                                                                                                                                                                                                                                                                                                                                                              |
| ----------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------ | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| **00. Intro & 01. ISA & Compiler Basics** | Compilation toolchain (`*.c` → Compiler → `*.s` → Assembler → `*.o` → Linker → `*.exe` → Loader); Front-End vs. Back-End; Compiler vs. Interpreter; Von Neumann & Programmer-Visible State (`PC`, Register File, Memory); RISC (MIPS 32-bit, load-store, R/I/J-type, word alignment, `lw`/`sw`, `beq`/`bne`, `j`/`jal`/`jr`); CFG & Basic Blocks.                                                                                                                                                                        | Our project implements the **Front-End** (Scanner, Parser/AST, Semantic Analyzer). `symtab.c` assigns per-scope `Location` (`0, 1, 2...`) representing stack/frame slots (`$fp`/`$sp`) for later Code Generation; C-Minus `int` maps to 32-bit ALU words; `if`/`while` linearize to basic blocks (`beq`/`bne`/`j`); `CallK`/`ReturnK` map to `jal`/`jr`.                                                                                          |
| **02. Lexical Analysis**                  | Triad: **RE** (Specification) → **DFA** (Recognition) → **Thompson's Construction + Subset Construction (`ε-closure`) + DFA Minimization (Partition Refinement) / Flex** (Automation); NFA vs. DFA; Longest Match & Rule Priority; Combined multi-token NFA→DFA; Lex/Flex 3 sections, metacharacters, `yytext`, `yyleng`, start conditions (`<>`).                                                                                                                                                                       | `cminus.l` (`cminus_lex`) automates `RE → NFA → DFA → Table` via Flex (`%x COMMENT`, keywords before `{identifier}`). `scan.c` (`cminus_cimpl`) is a hand-coded minimized DFA (`START`, `INID`, `INNUM`, `INLT`, `INOVER`, `INCOMMENT`, `INCOMMENT_`, etc.) using `INID` + `reservedLookup()` instead of per-keyword DFA states.                                                                                                                  |
| **03. Syntax Analysis - 1**               | Triad: **CFG** → **Parse Tree / AST** → **Top-Down (Recursive Descent / LL(1)) & Bottom-Up**; Why REs cannot parse nested constructs (`{^i }^i`); Leftmost vs. Rightmost derivation; Ambiguity (precedence, left/right/non-associativity, dangling-else `MIF`/`UIF`); Left Factoring & Left Recursion Elimination; `Nullable`, `FIRST`, `FOLLOW`, LL(1) Predictive Parsing Table; Error handling philosophy.                                                                                                             | Explains why C-Minus comments are **non-nested** (DFA-friendly) while `{ ... }` blocks require a CFG; why `cminus.y` uses left-recursion for `+`/`-`/`*`/`/` (left-assoc), right-recursion for `=` (right-assoc), and no recursion for `relop` (non-assoc: `a < b < c` is a syntax error!); why `cminus.y` is NOT LL(1) as written (left recursion + common prefixes).                                                                            |
| **04. Syntax Analysis - 2**               | Bottom-Up Shift-Reduce Parsing (reverse rightmost derivation); LR(0) NFA/DFA & Action/Goto tables (`<symbol, state>` stack); `LR(0) ⊂ SLR(1) ⊂ LALR(1) ⊂ LR(1)` hierarchy; LR(1) Closure/Goto (`[X → α.β, λ]`); LALR(1) core-merging; Automatic Disambiguation (`Stack(op)` vs. `Input(op)` precedence); Implicit AST construction on the LR value stack.                                                                                                                                                                | Bison compiles `cminus.y` into an **LALR(1)** parser. `%nonassoc IFX` / `%nonassoc ELSE` implements Stack-vs-Input automatic disambiguation (`Input(ELSE) > Stack(IFX)` → Shift). `YYSTYPE = TreeNode *` stores AST subtrees on Bison's stack and reduces `$1..$n` into `$$`. Compare Lecture's `S → L = R \| R` with C-Minus `expression : var ASSIGN expression \| simple_expression`.                                                          |
| **05. Semantic Analysis**                 | Lexical vs. Syntax vs. Semantic error classification; Lexical Scope & 5 Symbol Table ops (`insert_scope`, `exit_scope`, `find_symbol`, `add_symbol`, `check_scope`); Forward references (C-Minus vs. Python vs. C) & Option #1 (full table) vs. Option #2 (partial table); Static vs. Dynamic Typing; Structural vs. Name Equivalence; SDD vs. AST Traversal (`traverse(t, preProc, postProc)`); Logical Inference Rules (`O ⊢ e : T`, `O[T/x]`, `M`) & Proof Trees; Subtyping (`≤`, `lub`); Static vs. Dynamic Scoping. | `symtab.c` directly implements the 5 operations (`scope_create`, scope return, `st_lookup`, `st_insert`, `st_lookup_excluding_parent`). `analyze.c` uses **Option #2** (partial table during Pass 1 `buildSymtab`) to enforce C-Minus's declare-before-use rule, and **Option 2** (post-order AST traversal `typeCheck`) rather than SDD to check formal C-Minus type rules (`int` conditions, `int`/`int[]` assignment, static lexical scoping). |

---

## Part A: Multiple-Choice Questions (MCQs)

### Q1. Lexical Specification of C-Minus (Lecture 02 & Phase 1)

Which of the following is a **valid** token sequence in C-Minus?

- A. `int _count = 10;`
- B. `// comment` (treated as a comment and skipped)
- C. `/* outer /* inner */ x = 1; */` (both `*/` close nested comments so `x = 1;` is skipped)
- D. `if1 = 2;` (where `if1` is a single `ID` token)

**Answer: D**

- **Explanation:**
  - `A` is invalid because C-Minus identifiers follow `letter (letter | digit)*` where `letter = [a-zA-Z]`; `_` produces `ERROR: _`.
  - `B` is wrong because C-Minus has **no** single-line `//` comments; `//` is scanned as two `OVER` (`/`) tokens.
  - `C` is wrong because C-Minus comments **cannot be nested**: the inner `/*` is ignored, the first `*/` closes the comment, `x = 1;` is tokenized normally, and the trailing `*/` becomes `TIMES` followed by `OVER`.
  - `D` is correct: the **longest-match** rule (Lecture 02 Slide 14 & Slide 50) scans `if1` as a single `ID` token rather than keyword `if` + `1`.

---

### Q2. Longest Match & Rule Priority in Flex (`cminus.l`, Lecture 02)

In `cminus.l`, suppose the rule `{identifier}` (`{letter}({letter}|{digit})*`) is placed **above** `"if" {return IF;}`. What token is returned for the input `if`?

- A. `IF`
- B. `ID`
- C. `ERROR`
- D. Compile-time error from Flex

**Answer: B (`ID`)**

- **Explanation:** Per the combined-DFA token matching rules (Lecture 02 Slides 14 & 50), Flex first applies **longest match** (checking if further transitions exist from an accepting state). When an accepting state matches **multiple rules of the exact same longest length** (`"if"`, length 2), Flex resolves the tie by picking the rule with the **highest priority (first listed in specification order)**. Therefore, reserved words (`"if"`, `"else"`, `"while"`, `"return"`, `"int"`, `"void"`) MUST appear **before** `{identifier}`. For `if1`, `{identifier}` matches length 3 while `"if"` matches length 2, so longest match picks `ID` regardless of order.

---

### Q3. Why Regular Expressions Cannot Parse Nested Constructs (Lectures 02 & 03)

Why does C-Minus forbid **nested** block comments (`/* /* ... */ */`) in the lexical specification, while allowing arbitrarily **nested** compound statements (`{ { ... } }`) in the syntax specification?

- A. Flex does not support the `*` character inside regular expressions.
- B. Regular expressions / finite state automata have a finite number of states and **cannot perform unbounded counting** (such as matching `/*^i */^i` or `{^i }^i`), whereas Context-Free Grammars (CFGs) can express nested balanced constructs via recursion.
- C. Nested comments would cause a reduce-reduce conflict in `cminus.y`.
- D. `scan.c` uses an NFA instead of a DFA.

**Answer: B**

- **Explanation:** Lecture 03 Slide 16 explicitly highlights `{^i }^i` as the canonical example of why **REs are not expressive enough for syntax analysis**: an FSA has only a fixed finite number of states, so it cannot count arbitrarily deep nesting. Keeping C-Minus comments **non-nested** allows the scanner (`scan.c` / `cminus.l`) to recognize comments with a tiny 2-state DFA (`INCOMMENT` and `INCOMMENT_`), while nested `{ ... }` blocks are recognized by the CFG production `compound_stmt → { local_declarations statement_list }` in `cminus.y`.

---

### Q4. DFA Lookahead & Backtracking (`scan.c`, Lecture 02)

When `scan.c` scans the input `a<=b`, how many times is `ungetNextChar()` called while recognizing the token `<=`?

- A. `0`
- B. `1`
- C. `2`
- D. `3`

**Answer: A (`0`)**

- **Explanation:** From `START`, reading `'<'` transitions to `INLT`. Next, `getNextChar()` reads `'='`, which immediately accepts `LE` (`<=`) and sets `state = DONE` **without** needing to look past `'='`. By contrast, scanning `<` in `a<b` reads `'<'` (`INLT`), then reads `'b'` to check if a longer transition (`<=`) exists (longest-match rule), fails to find `'='`, calls `ungetNextChar()` (`1` time) to push `'b'` back, and returns `LT`.

---

### Q5. Lexical Analysis Automation Pipeline (Lecture 02)

Which sequence correctly describes the **automatic lexer generation pipeline** (as used by Flex to build `lex.yy.c` from `cminus.l`)?

- A. CFG → Parse Tree → AST → Assembly
- B. Regular Expressions → (Thompson's Construction) → NFA → (Subset Construction via `ε-closure`) → DFA → (Minimization) → Transition Table
- C. Regular Expressions → (Subset Construction) → NFA → (Thompson's Construction) → DFA → Transition Table
- D. DFA → (Thompson's Construction) → RE → NFA → Table

**Answer: B**

- **Explanation:** Lecture 02 Slides 7, 22, 34–51 define the exact pipeline: **Specification (RE)** → **Thompson's construction** builds an NFA with `ε`-moves → **Subset construction** merges `ε-closure` sets into DFA states → **DFA optimization/minimization** merges indistinguishable states → **Table-driven DFA** (`state = Table[state, input[i]]`).

---

### Q6. Scanner vs. Parser Responsibilities (`globals.h`)

Why does `yacc/globals.h` wrap `#include "y.tab.h"` inside `#ifndef YYPARSER`?

- A. Because `y.tab.c` already contains the token `#define`/`enum` definitions generated by Bison, so including `y.tab.h` inside `y.tab.c` would cause duplicate/circular declarations or require `y.tab.h` before it exists.
- B. Because `YYPARSER` disables all token definitions in `main.c`.
- C. Because Flex cannot read `y.tab.h`.
- D. Because `YYPARSER` tells `gcc` to link `-lfl`.

**Answer: A**

- **Explanation:** `cminus.y` defines `#define YYPARSER` before `#include "globals.h"`. `y.tab.c` (generated by `yacc -d`) already contains the token enum/macros internally; other `.c` files (`main.c`, `util.c`, `lex.yy.c`, `analyze.c`) do not define `YYPARSER`, so they pull in `y.tab.h` via `globals.h` to get the exact integer token codes assigned by Bison.

---

### Q7. LR(1) Lookahead & `tokenString` Pitfall (`cminus.y`, Lecture 04)

In `cminus.y`, why is calling `copyString(tokenString)` inside the reduce action of `var_declaration : type_specifier ID SEMI` unreliable?

- A. `tokenString` is local to `scan.c` and cannot be accessed in `cminus.y`.
- B. Bison may already have read the next lookahead token (`;`), overwriting `tokenString` (and `lineno`) before the reduction action executes.
- C. `copyString` frees `tokenString`.
- D. `SEMI` is shifted before `ID`.

**Answer: B**

- **Explanation:** In an LALR(1) parser, Bison frequently fetches the 1-token lookahead (`yylex()`) to decide whether to shift or reduce _before_ executing a reduce action. Saving `attr.name = copyString(tokenString)` and `lineno` into `yylval` (and `yylloc`) inside `yylex()` guarantees each shifted token keeps its own lexeme and line number on Bison's value stack (Lecture 04 Slides 68–69).

---

### Q8. Bison Precedence & Automatic Disambiguation (Lecture 04 & `cminus.y`)

In Bison's declarations section:

```yacc
%nonassoc IFX
%nonassoc ELSE
%left PLUS MINUS
%left TIMES OVER
%right POW
```

Which statement is **correct** according to both Bison rules and Lecture 04's **Stack vs. Input precedence** model?

- A. `IFX` has the highest precedence.
- B. When the stack ends in `E + E` and the lookahead is `*`, `Input(*) > Stack(+)`, so the parser chooses **Shift**; when the stack ends in `E * E` and the lookahead is `*`, `Stack(*) > Input(*)`, so the parser chooses **Reduce**; when the stack ends in `E ^ E` and the lookahead is `^`, `Input(^) > Stack(^)`, so the parser chooses **Shift**.
- C. For a left-associative operator (`%left`), `Input(op) > Stack(op)` so the parser shifts.
- D. `%nonassoc` means Bison automatically converts conflicts into left-associative reductions.

**Answer: B**

- **Explanation:** In Bison, precedence increases from **top to bottom** (`POW` > `TIMES`/`OVER` > `PLUS`/`MINUS` > `ELSE` > `IFX`). Per Lecture 04 Slides 62–63:
  - Higher input precedence (`Input > Stack`) ⇒ **Shift**.
  - Higher stack precedence (`Stack > Input`) ⇒ **Reduce**.
  - **Left-associative** (`%left`): `Stack(op) > Input(op)` ⇒ **Reduce** (groups left: `(a * b) * c`).
  - **Right-associative** (`%right`): `Input(op) > Stack(op)` ⇒ **Shift** (groups right: `a ^ (b ^ c)`).

---

### Q9. Grammar Classes & Why `cminus.y` Cannot Be Parsed Directly by LL(1) (Lectures 03 & 04)

Which statement about the C-Minus grammar in `cminus.y` and the grammar hierarchy is **correct**?

- A. `cminus.y` is directly LL(1) because it has 0 conflicts in Bison.
- B. `cminus.y` is **not** LL(1) because it contains **left-recursive** productions (e.g., `additive_expression : additive_expression addop term`) and **common prefixes** (e.g., `var_declaration` and `fun_declaration` both begin with `type_specifier ID`), both of which bottom-up **LALR(1)** handles naturally.
- C. Every LALR(1) grammar is also SLR(1) and LR(0).
- D. Top-down LL(1) parsers construct a rightmost derivation in reverse.

**Answer: B**

- **Explanation:**
  - The grammar inclusion hierarchy (Lecture 04 Slides 20, 56) is `LR(0) ⊂ SLR(1) ⊂ LALR(1) ⊂ LR(1) ⊂ LR(k>1) ⊂ Unambiguous`.
  - Top-down LL(1) constructs a **leftmost** derivation and fails on left recursion (infinite recursion) and unfactored common prefixes. Bottom-up LR/LALR(1) constructs a **rightmost derivation in reverse** and thrives on left-recursive productions (which keep the LR stack shallow and enforce left-associativity).

---

### Q10. Error Classification Across Compiler Phases (Lecture 05 Slide 7 & C-Minus)

Consider the following four C-Minus code snippets inside `int main(void) { ... }`:

1. `in$ a;`
2. `int a; int b; int c; if (a < b < c) return 0;`
3. `void x; x = 1;`
4. `{ int a; a = 1; } { a = 2; }`

How does our C-Minus compiler classify the **first** error in each snippet?

- A. (1) Lexical, (2) Semantic, (3) Syntax, (4) Semantic
- B. (1) Lexical, (2) Syntax, (3) Semantic, (4) Semantic
- C. (1) Syntax, (2) Syntax, (3) Syntax, (4) Semantic
- D. (1) Lexical, (2) Valid, (3) Syntax, (4) Semantic

**Answer: B**

- **Explanation:**
  1. `in$ a;` — `$` is not in C-Minus's lexical alphabet ⇒ **Lexical error** (`ERROR: $` from scanner).
  2. `a < b < c` — In `cminus.y`, `simple_expression → additive_expression relop additive_expression` is **non-recursive** (relational operators are **non-associative**, Lecture 03 Slide 30) ⇒ **Syntax error** at the second `<`!
  3. `void x;` — `type_specifier → VOID` allows `void x;` syntactically in `cminus.y`; rejecting `void`-type variables is a **Semantic error** (`Error: The void-type variable is declared...`) in `analyze.c`!
  4. `{ int a; a = 1; } { a = 2; }` — `a`'s lexical scope ended at the first `}` (Lecture 05 Slide 7 & Slide 15) ⇒ **Semantic error** (`undeclared variable "a"`).

---

### Q11. C-Minus Scope Rules vs. C and Python (Lecture 05 Slides 29–31 & Phase 3)

Suppose function `main` calls helper function `foo` on line 5, and `foo` is defined on line 10 (with no prior declaration). What happens in C-Minus?

- A. Valid; C-Minus hoists all top-level function definitions before type checking (like Python).
- B. Syntax error in `cminus.y`.
- C. Semantic error at line 5 (`undeclared function "foo"`), and another semantic error at line 10 (`Symbol "foo" is redefined`).
- D. Valid only if `foo` returns `void`.

**Answer: C**

- **Explanation:** Lecture 05 Slide 29 contrasts **C-Minus** (declare functions before usage), **Python** (can use functions before declaration), and **C** (separate prototype/body declaration). Because `buildSymtab` uses **Option #2** (Slide 31: simultaneously building and querying the _partial_ symbol table during Pass 1), calling `foo` on line 5 finds no `foo` in `globalScope`, emits `Error: undeclared function "foo" is called at line 5`, and implicitly inserts `foo` (`undetermined`) into `globalScope`. Reaching `foo`'s definition on line 10 then finds `foo` already in `globalScope`, triggering `Error: Symbol "foo" is redefined at line 10 (already defined at line 5)`. In Pass 2, line 5 also triggers `Error: Invalid function call at line 5 (name : "foo")`.

---

### Q12. Built-in Functions & Line Numbers (Phase 3)

Which statement about C-Minus built-in functions (`input` and `output`) is **correct**?

- A. They are reserved words recognized by the scanner.
- B. They are inserted into the global symbol table at line `0`, with `input() -> int` (`void` param) and `output(int value) -> void`.
- C. Only `main` can call `input` and `output`.
- D. `output(5)` can be used as an array index `x[output(5)]` because `output` takes an `int`.

**Answer: B**

- **Explanation:** `input` and `output` are **identifiers** (`ID`), NOT reserved words. They are pre-populated in `globalScope` at line `0` via `initBuiltins()` before traversing the AST (`input`: `Location 0`, `output`: `Location 1`, with `value` at `Location 0` in `output`'s scope). `x[output(5)]` is invalid because `output`'s return type is `void`, not `int`.

---

### Q13. Cascading Errors vs. Non-Cascading Errors in Type Checking (Phase 3)

Consider two statements inside `int main(void)`:

1. `z = x + y;` (where `int x; int y[5]; int z;`)
2. `y[output(5)] = 3 + 5;` (where `int y[5];`)

According to the project specification (`test_4.cm` / `result_4.txt` and Project Overview Slide 89), which semantic errors are reported?

- A. Statement 1 reports only `invalid operation`; Statement 2 reports only `Invalid array indexing`.
- B. Statement 1 reports `invalid operation` AND `invalid assignment`; Statement 2 reports only `Invalid array indexing`.
- C. Statement 1 reports `invalid operation` AND `invalid assignment`; Statement 2 reports `Invalid array indexing` AND `invalid assignment`.
- D. Both report only `invalid assignment`.

**Answer: B**

- **Explanation:**
  - For `z = x + y;` (Slide 89): `x + y` (`int + int[]`) is an invalid operation and evaluates to type `Undetermined`. Assigning `Undetermined` to `z` (`int`) then triggers `Error: invalid assignment`.
  - For `y[output(5)] = 3 + 5;` (`test_4.cm` / `result_4.txt`): `y` is a valid `int[]` variable, so even though index `output(5)` (`void`) triggers `Error: Invalid array indexing at line ... (name : "y"). indicies should be integer`, the indexed expression `y[...]` still evaluates to element type `int`, so `y[...] = 3 + 5` does **not** emit a spurious `invalid assignment` error.

---

### Q14. AST Structure in `globals.h` and `util.c` (Lecture 03 & Phase 2)

In `TreeNode`, why does `printTree()` iterate `for (i = 0; i < MAXCHILDREN; i++) printTree(tree->child[i]);` followed by `tree = tree->sibling;`?

- A. To print nodes in breadth-first (BFS) order.
- B. To perform a depth-first (DFS) pre-order traversal of children (vertical tree hierarchy) and iterate horizontally through statement/declaration/parameter/argument lists via `sibling`.
- C. Because C-Minus functions can have at most 3 statements.
- D. To evaluate expressions bottom-up.

**Answer: B**

- **Explanation:** Variable-length lists (`declaration-list`, `param-list`, `local-declarations`, `statement-list`, `arg-list`) are linked horizontally using `sibling`, while fixed structural subtrees (up to `MAXCHILDREN = 3`, e.g., `IfK`: condition `child[0]`, then `child[1]`, else `child[2]`) are stored in `child[]`. Incrementing `indentno` inside `printTree()` indents children while keeping siblings at the same indentation level. Unlike a **Parse Tree**, the AST omits non-terminals like `simple_expression`, `additive_expression`, `term`, `factor`, and punctuation tokens (`;`, `(`, `)`) (Lecture 03 Slide 34).

---

### Q15. Static vs. Dynamic Typing & Type Equivalence (Lecture 05 Slides 35–42)

Which of the following statements about type systems is **correct**?

- A. C-Minus is dynamically typed because type checking runs in a second pass after parsing.
- B. Under **name equivalence**, two `struct` types with identical fields (`cs_stu` and `ds_stu`) are considered equivalent.
- C. C-Minus is **statically typed** (all type checking happens at compile time before execution, incurring zero runtime type-check overhead), and represents types as unique `ExpType` enum constants (`Void`, `Integer`, `IntegerArray`, `VoidArray`, `Undetermined`) enabling `O(1)` comparison via `==`.
- D. Machine code is statically typed.

**Answer: C**

- **Explanation:** Per Lecture 05 Slides 35, 38, 41–42:
  - **Statically typed** (C, Java, C-Minus) checks types at compile time with no runtime overhead; **Dynamically typed** (Python, Lisp, Perl) checks at runtime; **Untyped** (machine code) does no type checking.
  - Under **structural equivalence**, identical memory layouts match; under **name equivalence**, different type names are distinct even with identical fields (`cs_stu != ds_stu`).
  - C-Minus uses Option 2 from Slide 41 (unique enum values compared via `==`).

---

### Q16. Static Scoping vs. Dynamic Scoping (Lecture 05 Slides 80–84)

Consider the following program:

```c
int x; /* assume initialized to 50 */
int func2(void) { return x; }
int func1(void) { int x; x = 10; return func2(); }
int main(void) { return func1(); }
```

What does `main()` return under **Static (Lexical) Scoping** (as in C-Minus / C) vs. **Dynamic Scoping** (as in Perl's `local`)?

- A. Static: `10`, Dynamic: `50`
- B. Static: `50`, Dynamic: `10`
- C. Static: `50`, Dynamic: `50`
- D. Static: compile error, Dynamic: `10`

**Answer: B**

- **Explanation:** Under **static (lexical) scoping** (Lecture 05 Slide 82), `func2`'s symbol table `parent` is `globalScope`, so `x` inside `func2` statically resolves to global `x` (`50`). Under **dynamic scoping** (Slide 83), `x` is resolved by searching the runtime **call stack** (`func2` → `func1` → `main`), finding `func1`'s local `x` (`10`).

---

### Q17. Front-End vs. Back-End & MIPS ISA Basics (Lecture 01)

In Lecture 01's 32-bit MIPS RISC architecture, how does a compiled C-Minus program represent a function call `foo(a)` and array access `arr[i]`?

- A. Both are executed in a single CISC memory-to-memory instruction.
- B. MIPS is a **load-store** architecture with fixed 32-bit (4-byte aligned) instructions: `arr[i]` computes byte address `base + i * 4` and uses `lw`/`sw` (I-type); calling `foo` uses `jal` (J-type, saving `PC + 4` in `$ra`) and returning uses `jr $ra` (R-type).
- C. `beq` uses a 26-bit absolute address while `j` uses a 16-bit PC-relative offset.
- D. Register allocation and instruction selection are performed during Semantic Analysis in the Front-End.

**Answer: B**

- **Explanation:** Per Lecture 01 Slides 25, 32–40, 51:
  - MIPS is 32-bit byte-addressable, word size = 4 bytes, fixed 4-byte aligned instructions (`PC = PC + 4`).
  - `beq`/`bne` are **I-type** with 16-bit signed word offset (`target = (PC + 4) + sign-extend(label) * 4`).
  - `j`/`jal` are **J-type** with 26-bit target (`(PC + 4)[31:28] || (zero-extend(label) * 4)`), and `jal` saves `PC + 4` into `$ra`; `jr` is **R-type** (`PC = RF[rs]`).
  - Instruction selection and register allocation belong to the **Back-End** (Code Generation), not Front-End Semantic Analysis.

---

### Q18. Type Inference Rules & Soundness (Lecture 05 Slides 52–60)

In formal static semantics, what does it mean for a type inference rule to be **sound**, and how does a **Proof Tree** relate to our C-Minus `analyze.c` implementation?

- A. Soundness means every program that runs without crashing can be typed; Proof Trees are built top-down in `preProc`.
- B. Soundness means whenever `⊢ e : T` is provable, `e` is guaranteed to evaluate to a value of type `T`; Proof Trees mirror the AST structure and are verified **bottom-up (post-order)** in `typeCheckRec` (computing child expression types before checking the parent node).
- C. Soundness means `e` has no syntax errors; Proof Trees are built during Flex scanning.
- D. Soundness requires dynamic type tags in the CPU hardware.

**Answer: B**

- **Explanation:** Lecture 05 Slides 58–60 define: _"An inference rule is sound if whenever `⊢ e : T`, `e` evaluates to a type `T`"_, and _"Types are checked in a bottom-up (post processing) pass over the AST node — for each node `e`, hypotheses are the proofs of type of `e`'s subexpressions and the conclusion is the type of `e`."_ That corresponds 1-to-1 to `typeCheckRec()` in `analyze.c`, which recursively calls `typeCheckRec(t->child[i], ...)` _before_ validating and assigning `t->type`.

---

## Part B: True / False with Justifications

### Q19.

**Statement:** In C-Minus, `/* comment 1 /* comment 2 */ int x;` declares an integer variable `x`.

**Answer: True.**

- **Justification:** C-Minus block comments **cannot be nested** (so a finite-state DFA can recognize them without unbounded counting). The inner `/*` is ignored, the first `*/` terminates the comment, and `int x;` is tokenized and parsed normally.

### Q20.

**Statement:** Converting an NFA to a DFA via subset construction always reduces the number of states.

**Answer: False.**

- **Justification:** Per Lecture 02 Slide 21, **DFAs generally require more states** than NFAs (in the worst case, up to `2^n` states for an `n`-state NFA, since each DFA state is a _set_ of NFA states). We convert NFA → DFA because DFAs have a single deterministic transition per `(state, input)` and no `ε`-moves, making table-driven execution `O(1)` per character. Redundant DFA states are then merged via **DFA minimization** (partition refinement, Slides 47–49).

### Q21.

**Statement:** In `scan.c`, if `lineBuf` has an identifier of 15 characters and `MAXTOKENLEN` is 40, `tokenString` must be checked with `tokenStringIndex < MAXTOKENLEN` rather than `<= MAXTOKENLEN`.

**Answer: True.**

- **Justification:** `tokenString` is declared as `char tokenString[MAXTOKENLEN+1];` (valid indices `0..MAXTOKENLEN`). When `state == DONE`, `tokenString[tokenStringIndex] = '\0';` writes the NUL terminator at `tokenStringIndex`. Using `<= MAXTOKENLEN` to append characters could let `tokenStringIndex` reach `MAXTOKENLEN + 1`, overflowing the buffer by 1 byte when writing `'\0'`.

### Q22.

**Statement:** In C-Minus's grammar (`cminus.y`), `a < b < c` is syntactically valid and evaluates as `(a < b) < c`, whereas `a = b = 1` is a syntax error.

**Answer: False.**

- **Justification:** The **exact opposite** is true (connecting Lecture 03 Slide 30 directly to `cminus.y`!):
  - `simple_expression : additive_expression relop additive_expression | additive_expression` has **no recursion**, making relational operators **non-associative** → `a < b < c` is a **syntax error**.
  - `expression : var ASSIGN expression | simple_expression` is **right-recursive**, making assignment `=` **right-associative** → `a = b = 1` is **syntactically valid** and parses as `a = (b = 1)`!

### Q23.

**Statement:** Left-recursive grammar productions (such as `additive_expression : additive_expression addop term | term`) cause infinite recursion in top-down recursive-descent / LL(1) parsers, but work cleanly in bottom-up LR / Bison parsers.

**Answer: True.**

- **Justification:** In top-down parsing (Lecture 03 Slides 44–45), expanding `S → Sα` repeatedly selects `S` before consuming any input token, causing infinite recursion; left recursion must be transformed to right recursion (`S → βS'`, `S' → αS' | ε`). In bottom-up LR parsing (Lecture 04), left recursion is actually _preferred_: it reduces early (keeping stack depth `O(1)`) and directly encodes left-associativity!

### Q24.

**Statement:** In `cminus.y`, using `%nonassoc IFX` / `%nonassoc ELSE` resolves the dangling-else shift/reduce conflict by choosing **reduce** when `ELSE` is the lookahead.

**Answer: False.**

- **Justification:** Because `%nonassoc ELSE` appears _after_ `%nonassoc IFX`, `ELSE` has **higher precedence** than `IFX` (`Input(ELSE) > Stack(IFX)` per Lecture 04 Slide 63). Therefore Bison resolves the shift/reduce conflict in favor of **shifting `ELSE`**, binding `else` to the **nearest** enclosing `if`. Choosing reduce would incorrectly bind `else` to the outer `if`.

### Q25.

**Statement:** Merging LR(1) states with identical production cores to form an LALR(1) parser reduces the table size to match SLR(1), and can never introduce any new conflicts.

**Answer: False.**

- **Justification:** Per Lecture 04 Slides 53–54, merging LR(1) states with the same item cores _does_ shrink the table size to match SLR(1) and **never introduces new shift/reduce conflicts** (if the original LR(1) grammar was conflict-free), **but it CAN introduce reduce/reduce conflicts** if two merged states have different reductions whose unioned lookahead sets overlap! That is why LALR(1) is strictly less powerful than LR(1) (`SLR(1) ⊂ LALR(1) ⊂ LR(1)`).

### Q26.

**Statement:** In C-Minus, a `compound-stmt` inside a `while` loop shares the exact same symbol table scope as the enclosing function so local variables cannot shadow parameters.

**Answer: False.**

- **Justification:** Only a function's **outermost** `compound-stmt` shares the function's scope (`nestedLevel == 1`) with its parameters (`isFuncBody == TRUE` in `analyze.c`). Any nested `compound-stmt` (inside `if`, `else`, `while`, or a nested `{ ... }`) creates a new child scope (`nestedLevel == 2, 3, ...`) whose `parent` points to the enclosing scope, allowing inner declarations to shadow outer variables/parameters.

### Q27.

**Statement:** Building the entire symbol table for all functions in Pass 1 and performing undeclared-function checks only in Pass 2 automatically enforces C-Minus's "declare before use" rule.

**Answer: False.**

- **Justification:** As shown in Lecture 05 Slides 29–31, if you build the **full** global symbol table first (Option #1) without separating declaration points, a forward call `foo(i, j)` inside `boo()` will find `foo` in the completed global table and falsely succeed! To enforce C-Minus's declare-before-use rule, `analyze.c` uses **Option #2** (Slide 31): simultaneously constructing the symbol table and querying the **partial** symbol table during Pass 1 (`buildSymtabRec`).

### Q28.

**Statement:** In C-Minus semantic analysis, assigning an `int[10]` array variable to an `int[5]` array variable (`a = b;`) is allowed.

**Answer: True (per Project Overview Slide 75).**

- **Justification:** Project Overview Slide 75 explicitly specifies: _"You are allowed to assign `int[]` to `int[]` (size does not matter)."_ In `analyze.c`, both `int[10]` and `int[5]` have the exact same type representation `IntegerArray` (ignoring array length), and `AssignK` accepts any assignment where both sides share the same type in `{Integer, IntegerArray}`.

### Q29.

**Statement:** The semantic analyzer (`buildSymtab` and `typeCheck`) runs even when the parser (`parse()`) encounters a syntax error.

**Answer: False.**

- **Justification:** In `main.c`, `yyerror()` sets `Error = TRUE`, and semantic analysis is guarded by `if (! Error) { buildSymtab(syntaxTree); typeCheck(syntaxTree); }`. If syntax errors occur, semantic analysis is skipped because the AST may be incomplete or `NULL`.

### Q30.

**Statement:** A single-pass AST traversal is sufficient for both symbol table construction and type checking in our C-Minus project architecture.

**Answer: False.**

- **Justification:** Project 3 explicitly uses a **two-pass** AST traversal (`buildSymtab` followed by `typeCheck`) rather than single-pass SDD during parsing. Pass 1 builds the hierarchical symbol table, attaches `scope` pointers to `FuncK`/`CompK` nodes, records line numbers, catches void declarations, redefinitions, and undeclared uses (inserting `Undetermined` stubs), and prints the symbol table; Pass 2 performs bottom-up expression type inference and statement checking using those scopes.

### Q31.

**Statement:** In `cminus.y`, an `if` statement whose condition spans lines 6–7 and whose body `{}` closes on line 8 reports `Error: invalid condition at line 6`.

**Answer: False.**

- **Justification:** Per Project Overview Slide 88, **statements** use their **ending line** (`8`), whereas **expressions** use their **starting line** (`6`), and **declarations** use their **identifier's line**. Thus, `if(x + \n y) \n {}` reports `Error: invalid operation at line 6` and `Error: invalid condition at line 8`.

### Q32.

**Statement:** If a programming language defines `char ≤ int ≤ float ≤ double`, the compiler can implicitly convert `float` to `int`, whereas converting `int` to `float` requires an explicit cast.

**Answer: False.**

- **Justification:** Per Lecture 05 Slide 77, **implicit conversion** is only safe from a **subtype to a supertype** (`char → int → float → double`). Converting a **supertype to a subtype** (`float → int`, which loses precision/fractional part) requires an **explicit conversion (cast)**.

---

## Part C: Short-Answer Conceptual & Design Questions

### Q33. The "Specification → Recognition → Automation" Triad Across All Three Compiler Phases (Lectures 02–05 ↔ Project 1–3)

Throughout Lectures 02–05, the lecturer frames each compiler phase around **Specification, Recognition, and Automation**. Complete the triad for all three phases and link each to our C-Minus implementation.

**Answer:**

1. **Phase 1 — Lexical Analysis (Lecture 02 ↔ `scan.c` / `cminus.l`):**
   - _Specification:_ **Regular Expressions (RE)** (e.g., `ID = [a-zA-Z][a-zA-Z0-9]*`, `NUM = [0-9]+`, keywords, operators).
   - _Recognition:_ **Deterministic Finite Automata (DFA)** (`scan.c`'s state machine or `lex.yy.c`'s transition table).
   - _Automation:_ **Thompson's Construction** (RE → NFA) → **Subset Construction** (`ε-closure`, NFA → DFA) → **DFA Minimization** → **Flex** (`cminus.l` → `lex.yy.c`).
2. **Phase 2 — Syntax Analysis (Lectures 03–04 ↔ `cminus.y`, `globals.h`, `util.c`):**
   - _Specification:_ **Context-Free Grammars (CFG)** (29 BNF rules of C-Minus in `cminus.y`).
   - _Recognition:_ **Parse Tree** (full derivation with all non-terminals) and **Abstract Syntax Tree (AST)** (`TreeNode` tree stripping non-terminals/punctuation).
   - _Automation:_ **Top-Down (LL(1) with `FIRST`/`FOLLOW`)** vs. **Bottom-Up (LR(0)/SLR(1)/LALR(1)/LR(1))** → **Yacc/Bison** (`cminus.y` → `y.tab.c`, LALR(1) parser).
3. **Phase 3 — Semantic Analysis (Lecture 05 ↔ `symtab.c`, `analyze.c`):**
   - _Specification:_ **Scope rules** (lexical scoping) and **Logical Rules of Inference** (`O, M ⊢ e : T`).
   - _Recognition:_ **Hierarchical Symbol Table** (scoped hash tables) and **Type Proof Trees** (matching AST nodes).
   - _Automation:_ **SDD (during parsing)** vs. **Two-Pass Recursive AST Traversal** (`traverse(t, preProc, postProc)` — used in `analyze.c` as `buildSymtab` + `typeCheck`).

---

### Q34. Explain the difference between `cminus_cimpl` and `cminus_lex`. Why does `scan.c` handle keywords differently from Flex's combined DFA?

**Answer:**

- `cminus_cimpl` implements the scanner using a **hand-coded DFA** in `scan.c` (`StateType`, `getNextChar()`, `ungetNextChar()`, `reservedLookup()`).
- `cminus_lex` implements the scanner using **Flex** (`cminus.l`), which automatically compiles all RE rules into a single **combined table-driven DFA** (Lecture 02 Slide 50) inside `lex.yy.c` (`yylex()`).
- Both share `main.c`, `util.c`, `util.h`, `globals.h`, and `scan.h`, exposing the identical `TokenType getToken(void)` interface and global `tokenString`. `cminus_lex` does not link `scan.c` because `cminus.l` defines `getToken(void)` itself (avoiding duplicate symbol errors).
- **Keyword Design Trade-Off (Lecture 02 Slide 50 vs. `scan.c`):**
  - Flex merges the per-keyword NFAs (`if`, `else`, `int`, `void`, `while`, `return`) with the `ID` NFA into one combined DFA, resolving accepting-state ties by rule priority. This creates many extra DFA states (one per prefix: `i`, `if`, `in`, `int`, `e`, `el`, `els`, `else`, ...).
  - Hand-coding all those states in `scan.c` would be tedious and error-prone. Instead, `scan.c` uses a single `INID` state to scan any `[a-zA-Z][a-zA-Z0-9]*` lexeme, then runs `reservedLookup(tokenString)` upon accepting to reclassify keywords! Both produce identical tokens.

---

### Q35. What are the three sections of a Flex (`.l`) file and a Bison (`.y`) file? What goes into each section?

**Answer:**
Both `.l` and `.y` files follow:

```text
Definition / Declarations Section
%%
Rules Section
%%
User Subroutines / Functions Section
```

- **In Flex (`cminus.l`, Lecture 02 Slides 25–30):**
  1. _Definitions_: `%{ ... %}` C headers/globals, `%option noyywrap`, named regex shorthands (`digit [0-9]`, `letter [a-zA-Z]`), and start conditions (`%x COMMENT`, matching `<>` in Lecture 02 Slide 30).
  2. _Rules_: `pattern { C action }` pairs (keywords, symbols, `{number}`, `{identifier}`, whitespace, comments, `.` for `ERROR`). Uses `yytext` (matched string pointer) and `yyleng` (length).
  3. _User Functions_: C helper functions copied verbatim to `lex.yy.c` (here, `TokenType getToken(void)`).
- **In Bison (`cminus.y`):**
  1. _Declarations_: `%{ ... %}` (`#define YYPARSER`, `#define YYSTYPE TreeNode *`, prototypes), `%token`, `%left`/`%right`/`%nonassoc` precedence declarations.
  2. _Rules_: CFG productions `lhs : rhs { semantic action } ;` using `$$` (LHS AST node) and `$1..$n` (RHS AST nodes) plus `@1..@n` locations.
  3. _User Functions_: `yyerror()`, `yylex()` wrapper calling `getToken()`, and `parse()`.

---

### Q36. Map the Five Symbol Table Operations (Lecture 05 Slide 18) Directly to `symtab.c` and `analyze.c`, and Explain `st_lookup` vs. `st_lookup_excluding_parent`

**Answer:**
Lecture 05 Slide 18 defines five canonical operations for a hierarchical lexical symbol table:

| Lecture 05 Operation | C-Minus Project Implementation (`symtab.c` / `analyze.c`)                                        | Purpose in C-Minus                                                                                                                                                                                                            |
| -------------------- | ------------------------------------------------------------------------------------------------ | ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| `insert_scope()`     | `scope_create(name, parent)` in `symtab.c` (called on `FuncK` and nested `CompK` in `analyze.c`) | Creates a child scope with `nestedLevel = parent->nestedLevel + 1`, `parent = currentScope`, appended to `scopeListHead..Tail`.                                                                                               |
| `exit_scope()`       | Returning from recursive call `buildSymtabRec(..., childScope, ...)`                             | Restores caller's `scope` pointer (implicit stack frame pop instead of explicit `scope_pop()`), while keeping the completed scope linked in `scopeListHead` for Pass 2 (`t->scope`) and `printSymTab()`.                      |
| `find_symbol(x)`     | `st_lookup(scope, name)`                                                                         | Walks `scope`, `scope->parent`, ..., up to `globalScope`. Used on **symbol uses** (`IdK`, `CallK`) in Pass 1 and Pass 2 to enforce **lexical scoping** (innermost visible declaration).                                       |
| `add_symbol(x)`      | `st_insert(scope, name, kind, type, lineno)`                                                     | Hashes `name` (`SIZE = 211`, `SHIFT = 4`), assigns `memloc = scope->location++`, prepends to bucket chain.                                                                                                                    |
| `check_scope(x)`     | `st_lookup_excluding_parent(scope, name)`                                                        | Searches **only** the current scope's hash table (not ancestors). Used on **declarations** (`VarK`, `FuncK`, `VarParamK`) to detect **redefinitions** in the same scope while permitting legal **shadowing** of outer scopes. |

---

### Q37. Why does the C-Minus semantic analyzer insert an _undeclared_ variable or function into the symbol table as `undetermined` instead of just printing an error and moving on?

**Answer:**

1. **Suppresses duplicate undeclared errors:** If `x` is used on lines 3 and 4 without declaration (Project Overview Slide 81), inserting `x` on line 3 prevents emitting `"Error: undeclared variable \"x\" is used at line 4"` again on line 4, while still recording line `4` in `x`'s `LineList`.
2. **Enables Pass 2 (`typeCheck`) to detect type-checking consequences:** Because `x` has type `Undetermined` (not `Integer`), Pass 2 detects invalid operations (`x + y`), invalid conditions (`if (x())`), invalid returns (`return x;`), and invalid function calls (`x(1, 2)` and `x()`), matching Project Overview Slides 79, 82, 83, and 84.
3. **Handles forward-called functions cleanly (Option #2 partial symbol table, Lecture 05 Slide 31):** If `foo()` is called on line 3 before its definition on line 10, `foo` is implicitly inserted in `globalScope` at line `3`, so line 10 accurately reports `"Symbol \"foo\" is redefined at line 10 (already defined at line 3)"`.

---

### Q38. Compare Two-Pass AST Traversal (`analyze.c`) vs. Syntax-Directed Definition (SDD, Lecture 05 Slides 43–49) for Semantic Analysis

**Answer:**

- **Option 1 — SDD (during parsing):** Semantic actions inside `cminus.y` compute `$$.type` and check types immediately upon every reduction (e.g., `E : E1 + T { if ($1.type == INT && $3.type == INT) $$.type = INT; else TypeCheckError("+"); }`).
  - _Pros:_ Single pass; no need to allocate a full AST if only checking simple expressions.
  - _Cons:_ Tightly couples syntax and semantics; hard to manage scopes cleanly without mid-rule actions; **cannot handle forward references** (e.g., mutual class/function references in OOP languages like `class A { B b; } class B {}`, Slide 49) or separate symbol-table printing before type checking.
- **Option 2 — AST Traversal (used in Project 3):** Build the complete AST first (`parse()`), then traverse it with `traverse(t, preProc, postProc)` (Lecture 05 Slide 48) in two passes:
  - Pass 1 (`buildSymtab`): pre-order scope entry/declaration + partial-table lookup for undeclared uses.
  - Pass 2 (`typeCheck`): post-order (bottom-up) type inference/checking matching formal Proof Trees.
  - _Pros:_ Clean modularity, easy multi-pass extensions, straightforward scope attachment (`t->scope`), and supports downstream Back-End IR/Optimization passes on the annotated AST.

---

### Q39. Describe how `cminus.y` and `analyze.c` assign `lineno` across the three categories of AST nodes (Declarations, Expressions, Statements).

**Answer:**

1. **Declarations & Parameters (`VarK`, `FuncK`, `VarParamK`):** `lineno` = the line number of the **identifier (`ID`)** (captured in `yylval->lineno` inside `yylex()`, e.g., in `int\n y;`, `y`'s line).
2. **Expressions (`IdK`, `ConstK`, `CallK`, `OpK`, `AssignK`):** `lineno` = the **starting line** of the expression (e.g., `$1->lineno` for `lhs op rhs` and `var = expr`).
3. **Statements (`CompK`, `IfK`, `WhileK`, `ReturnK`):** `lineno` = the **ending line** of the statement (e.g., `@4.last_line` of `}` for `CompK`, ending line of the body/else statement for `IfK`/`WhileK`, `@2.last_line`/`@3.last_line` of `;` for `ReturnK`).

---

### Q40. How Does Our C-Minus Front-End Connect to the Compiler Back-End & MIPS ISA (Lecture 01)?

Explain what artifacts our C-Minus compiler produces at the end of Phase 3, and how a Back-End targeting 32-bit MIPS (Lecture 01) would consume them.

**Answer:**
At the end of Phase 3, our Front-End produces a **type-checked AST** (`TreeNode *`) and a **hierarchical Symbol Table** (`ScopeList` with symbol `Kind`, `Type`, `Scope`, and integer `Location` per scope). A Back-End consumes these in three stages (Lecture 01 Slides 44, 50–51):

1. **Machine-Independent IR & CFG Generation:** Linearizes `IfK` and `WhileK` AST subtrees into **Basic Blocks** connected by conditional/unconditional branches (a **Control Flow Graph**, Lecture 01 Slide 37) and flattens nested `OpK` expressions into three-address code with virtual registers.
2. **Optimization:** Performs constant folding, dead-code elimination (removing unused variables), loop-invariant code motion, and common subexpression elimination on the IR/CFG (Slide 50).
3. **Machine-Dependent Code Generation (MIPS 32-bit):**
   - _Memory Layout:_ Uses `symtab.c`'s `Location` (`0, 1, 2...`) multiplied by **4 bytes** (MIPS word size) as offsets from `$gp` (globals) or `$fp`/`$sp` (parameters/locals) for `lw`/`sw` (I-type). Array `a[i]` computes `base + i * 4`.
   - _Instruction Selection:_ Maps `OpK` (`+`, `-`, `*`, `/`, `<`) to MIPS R-type/I-type ALU ops (`add`, `sub`, `mult`, `div`, `slt`, `addi`); maps `IfK`/`WhileK` to `beq`/`bne` and `j`; maps `CallK`/`ReturnK` to `jal` (saving `PC + 4` in `$ra`) and `jr $ra`.
   - _Register Allocation:_ Maps infinite virtual registers to MIPS's 32 physical 32-bit registers (`$0`–`$31`), spilling excess values to the stack.
   - Finally, the emitted assembly (`*.s`) passes to the **Assembler** → `*.o` → **Linker** (joining `input`/`output` runtime library objects) → **Executable** → **Loader** (into memory, Slide 7).

---

## Part D: Automata, Grammar, LL(1) & LR/LALR(1) Worked Problems

### Q41. Full Lexical Automation Pipeline: Thompson's Construction → Subset Construction → DFA Minimization for C-Minus `ID` (Lecture 02 Slides 36–49)

Consider the C-Minus identifier regular expression `L(L|D)*`, where `L = [a-zA-Z]` and `D = [0-9]`.

1. Construct the **NFA** using **Thompson's Construction**.
2. Convert the NFA to a **DFA** using **Subset Construction (`ε-closure` and `Δ`)**.
3. Minimize the resulting DFA using **Partition Refinement** (Lecture 02 Slides 48–49) and show how the minimized DFA matches `scan.c`!

**Answer:**

#### Step 1: Thompson's Construction (RE → NFA)

Using Lecture 02 Slides 38–39 primitives:

- Leading `L`: `0 --L--> 1`
- Union `(L|D)`: `6 --ε--> 2 --L--> 3 --ε--> 7` and `6 --ε--> 4 --D--> 5 --ε--> 7`
- Closure `(L|D)*`: new start `8`, new accepting `9` with `8 --ε--> 6`, `8 --ε--> 9`, `7 --ε--> 6`, `7 --ε--> 9`
- Concatenation `L` with `(L|D)*`: `1 --ε--> 8`
- **Start state:** `0`; **Accepting state:** `{9}`.

#### Step 2: Subset Construction (NFA → DFA)

- **Start DFA state `A`:**
  - `A = ε-closure(0) = {0}` _(non-accepting)_
  - `Δ(A, L) = ε-closure(move(A, L)) = ε-closure({1}) = {1, 8, 6, 2, 4, 9}` = **`B`** _(accepting, contains `9`)_
  - `Δ(A, D) = ∅` = **`E`** _(dead/trap state, non-accepting)_
- **DFA state `B = {1, 8, 6, 2, 4, 9}`:**
  - `Δ(B, L) = ε-closure({3}) = {3, 7, 6, 2, 4, 9}` = **`C`** _(accepting)_
  - `Δ(B, D) = ε-closure({5}) = {5, 7, 6, 2, 4, 9}` = **`D`** _(accepting)_
- **DFA state `C = {3, 7, 6, 2, 4, 9}`:**
  - `Δ(C, L) = ε-closure({3}) = C`
  - `Δ(C, D) = ε-closure({5}) = D`
- **DFA state `D = {5, 7, 6, 2, 4, 9}`:**
  - `Δ(D, L) = ε-closure({3}) = C`
  - `Δ(D, D) = ε-closure({5}) = D`
- **Dead state `E`:** `Δ(E, L) = E`, `Δ(E, D) = E`.

| Unminimized DFA State | Accepting? | On `L` | On `D` |
| --------------------- | ---------- | ------ | ------ |
| `A` (start)           | No         | `B`    | `E`    |
| `E` (dead)            | No         | `E`    | `E`    |
| `B`                   | **Yes**    | `C`    | `D`    |
| `C`                   | **Yes**    | `C`    | `D`    |
| `D`                   | **Yes**    | `C`    | `D`    |

#### Step 3: DFA Minimization (Partition Refinement)

- **Iter #1** (split non-accepting vs. accepting):
  `P = { {A, E}, {B, C, D} }`
- **Iter #2** (check pairs for distinguishability):
  - In `{A, E}`: `Δ(A, L) = B ∈ {B, C, D}`, while `Δ(E, L) = E ∈ {A, E}` → distinguishable! Split into `{A}` and `{E}`.
  - In `{B, C, D}`: on `L`, all go to `C ∈ {B, C, D}`; on `D`, all go to `D ∈ {B, C, D}` → indistinguishable! Stay merged.
  - `P = { {A}, {E}, {B, C, D} }`
- **Iter #3:** Re-check `{B, C, D}`: all transitions on `L` and `D` stay inside `{B, C, D}`. No sets change → **Finalized!**

**Project Connection:** The minimized DFA has just **2 live states**: `{A}` (`START` in `scan.c`) transitioning on `L` to `{B, C, D}` (`INID` in `scan.c`), which self-loops on `L | D` (`isalpha(c) || isdigit(c)`). Any other character triggers `ungetNextChar()` and accepts `ID` (then `reservedLookup()` checks for keywords)!

---

### Q42. Trace Hand-Coded C-Minus Scanner DFA State Transitions (`scan.c`)

Trace the states and transitions in `scan.c` starting from `START` for:

1. `/` followed by `*`, followed by `a`, `*`, `*`, `/`:
   - `START` --(`/` , `save=FALSE`)--> `INOVER`
   - `INOVER` --(`*`, `save=FALSE`)--> `INCOMMENT`
   - `INCOMMENT` --(`a`, `save=FALSE`)--> `INCOMMENT`
   - `INCOMMENT` --(`*`, `save=FALSE`)--> `INCOMMENT_`
   - `INCOMMENT_` --(`*`, `save=FALSE`)--> `INCOMMENT_` _(critical! staying in `INCOMMENT_`handles`\*\*/`)\_
   - `INCOMMENT_` --(`/`, `save=FALSE`)--> `START`
2. `/` followed by `x`:
   - `START` --(`/`)--> `INOVER`
   - `INOVER` --(`x`)--> calls `ungetNextChar()`, `save=FALSE`, `state=DONE`, `currentToken=OVER` (`/`).
3. `!` followed by `x`:
   - `START` --(`!`, `save=TRUE`)--> `INNE`
   - `INNE` --(`x`)--> calls `ungetNextChar()`, `save=FALSE`, `state=DONE`, `currentToken=ERROR` (`tokenString = "!"`).

---

### Q43. Converting C-Minus Grammar Subsets to LL(1): Left Recursion Elimination, Left Factoring, `Nullable`/`FIRST`/`FOLLOW`, and Predictive Parsing Table (Lecture 03 Slides 44–76)

Consider two subsets of our C-Minus grammar from `cminus.y`:

**(Part 1) Arithmetic Expressions:**

```text
E -> E + T | T
T -> T * F | F
F -> ( E ) | id
```

1. Eliminate left recursion to make the grammar LL(1).
2. Compute `Nullable`, `FIRST`, and `FOLLOW` for every non-terminal.
3. Construct the **LL(1) Predictive Parsing Table**.

**(Part 2) Left-Factoring `var` and `call` inside `factor`:**
In `cminus.y`:

```text
factor -> ( expression ) | var | call | NUM
var    -> ID | ID [ expression ]
call   -> ID ( args )
```

Why does this fail LL(1), and how do you **left-factor** it?

**Answer:**

#### Part 1: Left Recursion Elimination + `FIRST`/`FOLLOW` + LL(1) Table

1. **Eliminate Left Recursion** (`S → Sα | β` becomes `S → βS'`, `S' → αS' | ε`):
   ```text
   E  -> T E'
   E' -> + T E' | ε
   T  -> F T'
   T' -> * F T' | ε
   F  -> ( E ) | id
   ```
2. **`Nullable`, `FIRST`, and `FOLLOW`:**

| Non-Terminal | `Nullable` | `FIRST`     | `FOLLOW`         |
| ------------ | ---------- | ----------- | ---------------- |
| `E`          | `False`    | `{ (, id }` | `{ $, ) }`       |
| `E'`         | `True`     | `{ + }`     | `{ $, ) }`       |
| `T`          | `False`    | `{ (, id }` | `{ +, $, ) }`    |
| `T'`         | `True`     | `{ * }`     | `{ +, $, ) }`    |
| `F`          | `False`    | `{ (, id }` | `{ *, +, $, ) }` |

- _Key step to watch:_ Because `E'` is `Nullable`, in `E → T E'`, `FOLLOW(T)` receives **both** `FIRST(E') = {+}` **and** `FOLLOW(E) = {$, )}`! Likewise, because `T'` is `Nullable`, `FOLLOW(F)` receives `FIRST(T') = {*}` **and** `FOLLOW(T) = {+, $, )}`.

3. **LL(1) Predictive Parsing Table** (`table[X, t] = α` for `t ∈ FIRST(α)`, and for `t ∈ FOLLOW(X)` if `α` is nullable):

|      | `id`   | `+`      | `*`      | `(`     | `)` | `$` |
| ---- | ------ | -------- | -------- | ------- | --- | --- |
| `E`  | `T E'` |          |          | `T E'`  |     |     |
| `E'` |        | `+ T E'` |          |         | `ε` | `ε` |
| `T`  | `F T'` |          |          | `F T'`  |     |     |
| `T'` |        | `ε`      | `* F T'` |         | `ε` | `ε` |
| `F`  | `id`   |          |          | `( E )` |     |     |

Every cell has at most one production ⇒ **strictly LL(1)**!
_(Design note: Notice that eliminating left recursion produces a right-skewed parse tree for `1 - 2 - 3`, so a recursive-descent parser must manually loop/fold AST nodes left-to-right; Bison's bottom-up LR parser avoids this by supporting left recursion directly!)_

#### Part 2: Left-Factoring `factor`

- **Why it fails LL(1):** When predicting `factor` with lookahead `ID`, BOTH `var` (`ID` / `ID [ expression ]`) and `call` (`ID ( args )`) have `ID ∈ FIRST(...)`, creating a multi-entry LL(1) table conflict.
- **Left-Factored Grammar:**
  ```text
  factor      -> ( expression ) | NUM | ID factor_tail
  factor_tail -> [ expression ] | ( args ) | ε
  ```
  Now lookahead `[` chooses array indexing, `(` chooses function call, and any token in `FOLLOW(factor)` chooses `ε` (plain scalar variable)!

---

### Q44. Dangling Else: Ambiguity Trees, Shift/Reduce Conflict, `%nonassoc`, & Unambiguous `MIF`/`UIF` CFG (Lectures 03–04 & `cminus.y`)

Consider the C-Minus code:

```c
if (a < 0) if (a > 3) a = 3; else a = 4;
```

1. **Show the two possible interpretations (ASTs):**
   - **Interpretation 1 (Correct — nearest `if`):**
     `If Statement` (`a < 0`) → then-branch is `If-Else Statement` (`a > 3`, `a = 3`, `a = 4`).
   - **Interpretation 2 (Incorrect — outer `if`):**
     `If-Else Statement` (`a < 0`) → then-branch is `If Statement` (`a > 3`, `a = 3`), else-branch is `a = 4`.

2. **Why does Yacc/Bison report a Shift/Reduce conflict?**
   When the parser stack has `IF ( expr ) IF ( expr ) statement` and the lookahead is `ELSE`:
   - **Shift `ELSE`** continues `selection_stmt : IF ( expr ) statement . ELSE statement` for the **inner** `if`.
   - **Reduce `selection_stmt : IF ( expr ) statement .`** finishes the inner `if` as an unmatched `if`, letting the **outer** `if` claim `ELSE`.

3. **Method 1 — Automatic Disambiguation via Precedence (Lecture 04 Slides 62–63, used in `cminus.y`):**

   ```yacc
   %nonassoc IFX
   %nonassoc ELSE
   ...
   selection_stmt
       : IF LPAREN expression RPAREN statement %prec IFX
       | IF LPAREN expression RPAREN statement ELSE statement
       ;
   ```

   Because `Input(ELSE) > Stack(IFX)`, Bison resolves the conflict in favor of **Shift**, reporting **0 conflicts**.

4. **Method 2 — Pure Unambiguous CFG Refactoring (`MIF` / `UIF`, Lecture 03 Slide 33 & Lecture 04 Slide 61):**
   In C-Minus, **both** `if` and `while` must preserve matched/unmatched status (otherwise `if (a) while (b) if (c) s1; else s2;` remains ambiguous!):
   ```text
   statement      -> MIF | UIF
   MIF            -> IF ( expression ) MIF ELSE MIF
                   | WHILE ( expression ) MIF
                   | expression_stmt | compound_stmt | return_stmt
   UIF            -> IF ( expression ) statement
                   | IF ( expression ) MIF ELSE UIF
                   | WHILE ( expression ) UIF
   ```
   Every `if` between `if` and `else` must be `MIF` (all inner `if`s matched), making the grammar strictly unambiguous with 0 conflicts.

---

### Q45. LR(0) vs. SLR(1) vs. LR(1) vs. LALR(1): Lecture 04's Assignment Grammar vs. C-Minus `expression` (Lecture 04 Slides 39–54 & `cminus.y`)

Consider the classic grammar from Lecture 04 Slides 44 & 51–52:

```text
(G1)  S' -> S $
      S  -> L = R | R
      L  -> * R | id
      R  -> L
```

And compare it with C-Minus's assignment rule in `cminus.y`:

```text
(G2)  expression        -> var = expression | simple_expression
      simple_expression -> ... -> factor
      factor            -> var | NUM | ( expression ) | call
      var               -> ID | ID [ expression ]
```

1. Show why `(G1)` is **NOT SLR(1)**, yet **IS LR(1)** and **IS LALR(1)**.
2. Show which LR(1) states of `(G1)` are merged to form the LALR(1) DFA, and why merging introduces 0 conflicts here.
3. Explain why C-Minus's `(G2)` is **NOT LR(0)**, yet **IS SLR(1)** (unlike `(G1)`!).

**Answer:**

1. **Why `(G1)` fails SLR(1) but succeeds in LR(1):**
   - Compute `FOLLOW` sets for `(G1)`:
     - `FOLLOW(S) = { $ }`
     - `FOLLOW(L) = { =, $ }` (from `S → L = R` and `R → L`, `S → R`)
     - `FOLLOW(R) = { $, = }` (because `L → * R` puts `FOLLOW(L) ⊆ FOLLOW(R)`, so **`=` ∈ `FOLLOW(R)`**!)
   - In LR(0) State 5 (after shifting `L` from start state): `{ S → L . = R, R → L . }`:
     - **SLR(1)** checks `FOLLOW(R) = { $, = }`. Since `=` is in `FOLLOW(R)`, on lookahead `=` SLR(1) wants to **both Shift `=` and Reduce `R → L`** → **Shift/Reduce conflict**!
   - In **LR(1)** (Lecture 04 Slide 52), start state `I0` has `[S' → .S, $]`, `[S → .L = R, $]`, `[S → .R, $]`, `[R → .L, $]`, `[L → .* R, =/$]`, `[L → .id, =/$]`.
     - Advancing on `L` produces **State 2**: `{ [S → L . = R, $], [R → L ., $] }`.
     - Notice that the lookahead of `R → L .` in State 2 is **only `$`** (NOT `=`)! So on `=` it **Shifts**, and on `$` it **Reduces `R → L`** → **0 conflicts**!
     - Meanwhile, `=` as a lookahead of `R → L .` only appears inside `L → * . R` (State 4 → State 8: `{ [R → L ., $, =] }`), where `S → L . = R` is _not_ present, so there is no shift on `=`!

2. **LALR(1) State Merging on `(G1)`:**
   - Looking at the 14 LR(1) states in Lecture 04 Slide 52, states with **identical production cores** (differing only in lookaheads) are merged:
     - `State 4` (`$, =`) + `State 11` (`$`) → merged core `{ L → *.R, R → .L, L → .*R, L → .id }`
     - `State 5` (`$, =`) + `State 12` (`$`) → merged core `{ L → id. }`
     - `State 7` (`$, =`) + `State 13` (`$`) → merged core `{ L → *R. }`
     - `State 8` (`$, =`) + `State 10` (`$`) → merged core `{ R → L. }`
   - Critically, **State 2** has core `{ S → L.=R, R → L. }`, which is **different** from State 8/10's core `{ R → L. }`, so State 2 is **not** merged with them and keeps lookahead `$`!
   - Result: shrinks 14 LR(1) states down to **10 LALR(1) states** (same state count as SLR(1)) with **0 conflicts**!

3. **Why C-Minus `(G2)` is NOT LR(0), yet IS SLR(1):**
   - After seeing `var` in `(G2)`, the LR(0) state contains `{ expression → var . = expression, factor → var . }`. Because it has both a shift (`=`) and a reduction (`factor → var`), `(G2)` is **not LR(0)** (just like right-recursive `S → E + S | E` in Lecture 04 Slide 39!).
   - However, unlike `(G1)` which has pointer dereference `L → * R`, C-Minus has **no production where `factor` or `expression` can appear immediately before `=`**! Inspecting `cminus.y`, `FOLLOW(factor) = { *, /, +, -, <=, <, >, >=, ==, !=, ;, ), ], , }` — **`=` ∉ `FOLLOW(factor)`**!
   - Therefore, even **SLR(1)** resolves `{ expression → var . = expression, factor → var . }` cleanly (Shift on `=`, Reduce `factor → var` on `FOLLOW(factor)`).

---

### Q46. Checking Other Potential LALR(1) Conflicts in C-Minus (`cminus.y`)

Why does the C-Minus grammar have **no** conflict between:

1. `var_declaration : type_specifier ID SEMI` and `fun_declaration : type_specifier ID LPAREN params RPAREN compound_stmt`?
   - **Answer:** After shifting `type_specifier` and `ID`, the next lookahead is either `;` / `[` (for `var_declaration`) or `(` (for `fun_declaration`). Since `{;, [}` and `{ ( }` are disjoint, LALR(1) decides immediately with 1 token of lookahead.
2. `params : param_list | VOID` and `param : type_specifier ID ...` (where `type_specifier -> VOID`)?
   - **Answer:** After seeing `LPAREN VOID`, if the lookahead is `RPAREN` (`)`), the parser reduces `params -> VOID`; if the lookahead is `ID`, the parser reduces `type_specifier -> VOID`. Because `RPAREN != ID`, there is no reduce/reduce conflict in SLR(1)/LALR(1) (note: in **LR(0)** without lookahead, this _would_ be a reduce/reduce conflict!).
3. `var : ID` vs. `call : ID LPAREN args RPAREN` inside `factor`?
   - **Answer:** After shifting `ID`, if lookahead is `LPAREN` (`(`), it shifts `(` for `call`; if lookahead is `LBRACE` (`[`), it shifts `[` for array `var`; for any other valid `FOLLOW(var)` token (`=`, `;`, `)`, `]`, `,`, operators), it reduces `var -> ID`.

---

### Q47. Shift-Reduce LR Parsing Table Execution Trace (Lecture 04 Slides 29–35)

Using the SLR(1) parsing table from Lecture 04 Slide 43 for the right-recursive grammar `S' → S $`, `S → E + S | E`, `E → num`:

| State | `num` | `+`        | `$`        | `E`  | `S`  |
| ----- | ----- | ---------- | ---------- | ---- | ---- |
| 1     | `s4`  |            |            | `g2` | `g6` |
| 2     |       | `s3`       | `r(S→E)`   |      |      |
| 3     | `s4`  |            |            | `g2` | `g5` |
| 4     |       | `r(E→num)` | `r(E→num)` |      |      |
| 5     |       |            | `r(S→E+S)` |      |      |
| 6     |       |            | `accept`   |      |      |

Trace the `<symbol, state>` stack, remaining input, and actions for the input `num + num $`.

**Answer:**

| Step | Stack (`<symbol, state>`)           | Remaining Input | Action & `Goto`                                                      |
| ---- | ----------------------------------- | --------------- | -------------------------------------------------------------------- |
| 1    | `<dummy, 1>`                        | `num + num $`   | `action[1, num]` = **Shift 4**                                       |
| 2    | `<dummy, 1> <num, 4>`               | `+ num $`       | `action[4, +]` = **Reduce `E → num`** (pop 1; `goto[1, E] = 2`)      |
| 3    | `<dummy, 1> <E, 2>`                 | `+ num $`       | `action[2, +]` = **Shift 3** _(resolved LR(0) conflict via SLR(1)!)_ |
| 4    | `<dummy, 1> <E, 2> <+, 3>`          | `num $`         | `action[3, num]` = **Shift 4**                                       |
| 5    | `<dummy, 1> <E, 2> <+, 3> <num, 4>` | `$`             | `action[4, $]` = **Reduce `E → num`** (pop 1; `goto[3, E] = 2`)      |
| 6    | `<dummy, 1> <E, 2> <+, 3> <E, 2>`   | `$`             | `action[2, $]` = **Reduce `S → E`** (pop 1; `goto[3, S] = 5`)        |
| 7    | `<dummy, 1> <E, 2> <+, 3> <S, 5>`   | `$`             | `action[5, $]` = **Reduce `S → E + S`** (pop 3; `goto[1, S] = 6`)    |
| 8    | `<dummy, 1> <S, 6>`                 | `$`             | `action[6, $]` = **Accept!**                                         |

---

### Q48. LR Value Stack Reduction & Implicit AST Construction Trace (Lecture 04 Slides 68–69 & `cminus.y`)

Trace Bison's value stack (`YYSTYPE = TreeNode *`) during parsing of `u - u / v * v` in `cminus.y`:

1. Shift `ID("u")` (`yylval = IdK("u")`) → reduce `var -> ID` (`$$ = $1`) → `factor` → `term` → `additive_expression`. Stack: `[IdK("u")]`.
2. Shift `MINUS` → reduce `addop -> MINUS` (`$$ = OpK(-)`). Stack: `[IdK("u"), OpK(-)]`.
3. Shift `ID("u")` → `var` → `factor` → `term`. Stack: `[IdK("u"), OpK(-), IdK("u")]`.
4. Shift `OVER` → reduce `mulop -> OVER` (`OpK(/)`). Stack: `[IdK("u"), OpK(-), IdK("u"), OpK(/)]`.
5. Shift `ID("v")` → `var` → `factor`. Stack: `[IdK("u"), OpK(-), IdK("u"), OpK(/), IdK("v")]`.
6. **Reduce `term -> term mulop factor`:** pops `$3 = IdK("v")`, `$2 = OpK(/)`, `$1 = IdK("u")`; sets `$2->child[0] = $1`, `$2->child[1] = $3`; pushes `$$ = OpK(/)`.
   Stack: `[IdK("u"), OpK(-), OpK(/)(u, v)]`.
7. Shift `TIMES` → reduce `mulop -> TIMES` (`OpK(*)`).
8. Shift `ID("v")` → `var` → `factor`.
9. **Reduce `term -> term mulop factor`:** pops `$3 = IdK("v")`, `$2 = OpK(*)`, `$1 = OpK(/)(u, v)`; sets `$2->child[0] = $1`, `$2->child[1] = $3`; pushes `$$ = OpK(*)`.
   Stack: `[IdK("u"), OpK(-), OpK(*)(OpK(/)(u, v), v)]`.
10. **Reduce `additive_expression -> additive_expression addop term`:** pops `$3 = OpK(*)`, `$2 = OpK(-)`, `$1 = IdK("u")`; sets `$2->child[0] = $1`, `$2->child[1] = $3`; pushes `$$ = OpK(-)`.

This directly illustrates Lecture 04 Slides 68–69 (_Implicit AST Construction in LR_): subtrees live on the parser stack, and each reduction pops `$n..$1`, builds the parent AST node `$$`, and pushes `$$` back. The left-recursive rules naturally enforce **left-associativity** (`(u / v) * v`) and higher precedence of `*`/`/` over `+`/`-`!

---

## Part E: Code-Tracing, Formal Type Proofs & Output Prediction

### Q49. Predict Scanner Output (`cminus_cimpl` / `cminus_lex`)

Given the following C-Minus file `sample.cm` (lines 1–6):

```c
1: /* test /* nested? */
2: int a1;
3: a1 = 10;
4: if (a1 >= 5) return a1;
5: // end
6: !
```

Write the exact output of `./cminus_cimpl sample.cm` (and `./cminus_lex sample.cm`).

**Answer:**

```text

C-MINUS COMPILATION: sample.cm
	2: reserved word: int
	2: ID, name= a1
	2: ;
	3: ID, name= a1
	3: =
	3: NUM, val= 10
	3: ;
	4: reserved word: if
	4: (
	4: ID, name= a1
	4: >=
	4: NUM, val= 5
	4: )
	4: reserved word: return
	4: ID, name= a1
	4: ;
	5: /
	5: /
	5: ID, name= end
	6: ERROR: !
	7: EOF
```

- **Key traps tested:**
  - Leading blank line before `C-MINUS COMPILATION:`, tab `\t` before `<lineno>: `.
  - Line 1 `/* nested? */` closes at the first `*/` (no nesting).
  - `a1` is a single `ID` (`ID, name= a1` — no space before `=`, one space after `=`), `NUM, val= 10`.
  - Line 5 `//` produces two `/` tokens followed by `ID, name= end`.
  - Line 6 lone `!` produces `ERROR: !`; trailing newline puts `EOF` on line `7`.

---

### Q50. Predict Parse Tree vs. AST Output (`cminus_parser`, Lecture 03 Slide 34)

Given:

```c
int arr[4];
void f(int a[], void b) {
    if (a[0] <= 3) ;
    else return;
}
```

1. Write the exact `Syntax tree:` (AST) output of `cminus_parser`.
2. Name **three** elements present in the **Parse Tree** of `if (a[0] <= 3) ; else return;` that are **discarded** in the AST.

**Answer:**

1. **Exact AST output:**
   Because `expression_stmt : SEMI { $$ = NULL; }`, `IfK->child[1]` is `NULL` (so nothing is printed for the empty then-branch), and `IfK->child[2]` is `ReturnK` (`Non-value Return Statement`):

   ```text
   Syntax tree:
     Variable Declaration: name = arr, type = int[]
       Const: 4
     Function Declaration: name = f, return type = void
       Parameter: name = a, type = int[]
       Parameter: name = b, type = void
       Compound Statement:
         If-Else Statement:
           Op: <=
             Variable: name = a
               Const: 0
             Const: 3
           Non-value Return Statement
   ```

   - _Key traps:_ Parser does **not** reject `void b` (that is a semantic error!); `return;` prints `Non-value Return Statement`; array declaration `int arr[4];` has `Const: 4` as its child while array parameter `int a[]` has no size child.

2. **Discarded Parse Tree details (Lecture 03 Slide 34):**
   - Intermediate chain non-terminals (`statement`, `selection_stmt`, `expression`, `simple_expression`, `additive_expression`, `term`, `factor`, `var`, `relop`).
   - Syntactic punctuation/delimiters (`(`, `)`, `[`, `]`, `{`, `}`, `;`).
   - Empty `expression_stmt : SEMI` (reduced to `NULL`, not an AST node).

---

### Q51. Predict Symbol Table & Semantic Errors (Full Two-Pass Trace)

Consider the following C-Minus program:

```c
 1: int g;
 2: void foo(int a, int b[]) {
 3:     int a;
 4:     void c;
 5:     if (b) {
 6:         int a;
 7:         a = b[output(1)];
 8:         g = a + b;
 9:     }
10:     return a;
11: }
12: int main(void) {
13:     int x;
14:     x = foo(x, g);
15:     bar(1);
16:     return 0;
17: }
```

List every semantic error printed (in Pass 1 order, then Pass 2 order) with exact line numbers, and explain the scopes.

**Answer:**
**Pass 1 (`Building Symbol Table...`):**

1. Line 3 (`int a;`): `a` is in `foo`'s scope (`Nested Level 1`), where parameter `a` (line 2) already exists →
   `Error: Symbol "a" is redefined at line 3 (already defined at line 2)`
2. Line 4 (`void c;`): →
   `Error: The void-type variable is declared at line 4 (name : "c")`
3. Line 6 (`int a;` inside `if`'s `{ ... }`): **Legal!** Creates a nested scope (`Scope Name: foo`, `Nested Level: 2`), shadowing `foo`'s `a` with no error.
4. Line 15 (`bar(1);`): `bar` is undeclared →
   `Error: undeclared function "bar" is called at line 15`
   (Implicitly inserts `bar` as `Function`, `undetermined`, in `globalScope` at line 15.)

**Pass 2 (`Checking Types...`):**

1. Line 5 (`if (b) { ... }`):
   - First checks body (`{ ... }`):
     - Line 7 (`b[output(1)]`): `b` is `int[]` (valid), `output(1)` is `void` (invalid index) →
       `Error: Invalid array indexing at line 7 (name : "b"). indicies should be integer`
       (`b[...]` still evaluates to `int`, so `a = b[output(1)];` is valid!)
     - Line 8 (`g = a + b;`): `a` is `int` (inner `a` at level 2), `b` is `int[]` →
       `Error: invalid operation at line 8` (`a + b` becomes `undetermined`), followed by
       `Error: invalid assignment at line 8` (`g = undetermined`).
   - Then checks `if`'s condition `b` (`int[]` != `int`) →
     `Error: invalid condition at line 9` _(ending line of `if` statement is line 9!)_.
2. Line 10 (`return a;`): `foo` returns `void`, but `return a;` returns a value →
   `Error: Invalid return at line 10`
3. Line 14 (`x = foo(x, g);`):
   - `foo(x, g)` expects `(int, int[])`, passed `(int, int)` →
     `Error: Invalid function call at line 14 (name : "foo")`
   - Because `foo` has declared return type `void`, `x = foo(...)` assigns `void` to `int x` →
     `Error: invalid assignment at line 14`
4. Line 15 (`bar(1);`): `bar` was implicitly declared as `undetermined` →
   `Error: Invalid function call at line 15 (name : "bar")`

---

### Q52. Multiline Line-Number Calculation

What line numbers are printed in semantic errors for the following snippet?

```c
 1: int main(void) {
 2:     int
 3:         x;
 4:     int x;
 5:     int y[2];
 6:     x
 7:       + y
 8:       + 1;
 9:     while (x +
10:            y)
11:     {
12:     }
13:     return 0;
14: }
```

**Answer:**

- Line 4: `Error: Symbol "x" is redefined at line 4 (already defined at line 3)` _(declaration follows `ID` line 3, then line 4)_.
- Lines 6–8:
  - `Error: invalid operation at line 6` (for `x + y`, starting line = 6)
  - `Error: invalid operation at line 6` (for `(x + y) + 1`, starting line = 6)
- Lines 9–12:
  - `Error: invalid operation at line 9` (for `x + y`, starting line = 9)
  - `Error: invalid condition at line 12` (for `while (...) { ... }`, ending line = 12)

---

### Q53. Hash Bucket Ordering in `< Symbol Table >`

In `result_1.txt` (`gcd` and `main`), why does `main` appear **before** `input`, `output`, and `gcd` in `< Symbol Table >` even though `input` has `Location = 0`, `output` has `Location = 1`, `gcd` has `Location = 2`, and `main` has `Location = 3`?

**Answer:**
`symtab.c` stores symbols in a chained hash table of size `SIZE = 211` using `h = ((h << 4) + key[i]) % 211`, and `printSymTab()` iterates bucket indices `0` through `210` per scope:

- `hash("main") = 24`
- `hash("input") = 77`
- `hash("output") = 117`
- `hash("gcd") = 200`
  Since `24 < 77 < 117 < 200`, `main` is printed first in `global` scope regardless of insertion order (`Location` records insertion order).

---

### Q54. Formal Type Inference Rules & Proof Tree for C-Minus (Lecture 05 Slides 52–75 ↔ `analyze.c`)

1. Write formal **type inference rules** (using Lecture 05's `O, M ⊢ e : T` notation, where `O` is the variable type environment and `M` is the function signature table) for C-Minus:
   - Integer literal (`ConstK`)
   - Variable lookup (`IdK` scalar)
   - Array indexing (`IdK` with index)
   - Binary operator (`OpK`: `+`, `-`, `*`, `/`, `<=`, `<`, `>`, `>=`, `==`, `!=`)
   - Assignment (`AssignK`)
   - Function call (`CallK`)
   - `while` statement (`WhileK`)
     _(Highlight how C-Minus's `[While]` and `[Op]` differ from Lecture 05 Slides 64–66!)_
2. Given `O = { a : int[], i : int, x : int }` and `M(foo) = (int) → int`, draw the complete **Proof Tree** for:
   ```c
   a[i + 1] = foo(x)
   ```
   and explain how this Proof Tree corresponds to `typeCheckRec()` in `analyze.c`.

**Answer:**

#### 1. Formal C-Minus Inference Rules

```text
[Const]
    n is an integer literal (NUM)
    ─────────────────────────────
           O, M ⊢ n : int

[Var]
           O(x) = T
    ──────────────────────
        O, M ⊢ x : T

[ArrayIndex]
    O(a) = int[]    O, M ⊢ e : int
    ──────────────────────────────
           O, M ⊢ a[e] : int

[Op]   (op ∈ {+, -, *, /, <=, <, >, >=, ==, !=})
    O, M ⊢ e1 : int    O, M ⊢ e2 : int
    ──────────────────────────────────
          O, M ⊢ e1 op e2 : int

[Assign]
    O, M ⊢ v : T    O, M ⊢ e : T    T ∈ {int, int[]}
    ────────────────────────────────────────────────
                  O, M ⊢ v = e : T

[Call]
    M(f) = (T1, ..., Tn) → T_ret    O, M ⊢ e1 : T1  ...  O, M ⊢ en : Tn
    ───────────────────────────────────────────────────────────────────
                       O, M ⊢ f(e1, ..., en) : T_ret

[While]
    O, M ⊢ e : int    O, M ⊢ s : void
    ─────────────────────────────────
        O, M ⊢ while (e) s : void
```

- **Crucial Exam Trap (Lecture 05 vs. C-Minus):** Lecture 05 Slides 64–66 assume a language with a `bool` type (`⊢ e1 : bool` for `if`/`while` and relational ops). **C-Minus has NO `bool` type** — relational ops return `int`, and both `if` and `while` require condition type `int` (`t->child[0]->type != Integer` in `analyze.c`).

#### 2. Proof Tree for `a[i + 1] = foo(x)`

```text
                   O(i) = int       1 is NUM
                   ────────── [Var] ──────── [Const]
O(a) = int[]       O ⊢ i : int      O ⊢ 1 : int               O(x) = int
────────────       ──────────────────────────── [Op]          ────────── [Var]
O(a) = int[]             O ⊢ i + 1 : int       M(foo)=(int)→int  O ⊢ x : int
──────────────────────────────────────── [ArrayIndex] ────────────────────── [Call]
          O, M ⊢ a[i + 1] : int                        O, M ⊢ foo(x) : int
          ──────────────────────────────────────────────────────────────── [Assign]
                         O, M ⊢ a[i + 1] = foo(x) : int
```

- **Correspondence to `analyze.c`:** `typeCheckRec()` performs a **post-order (bottom-up)** DFS on the AST: it resolves leaves `i`, `1`, `x` first (`IdK`/`ConstK`), then reduces `i + 1` (`OpK`), then `a[i + 1]` (`IdK` with child) and `foo(x)` (`CallK`), and finally checks `=` (`AssignK`). Every horizontal bar in the proof tree is one `switch` case in `typeCheckRec()`!

---

### Q55. Static vs. Dynamic Scoping Trace & Subtyping / `lub` Exercise (Lecture 05 Slides 76–84)

**(Part 1)** Consider the following C-Minus-style program (with initializers added for illustration):

```c
int x = 1;
int g(void) { return x; }
int f(int x) {
    int y;
    {
        int x = 3;
        y = g();
    }
    return x + y;
}
int main(void) { return f(2); }
```

What value does `main()` return under:

1. **Static (Lexical) Scoping** (C-Minus / `symtab.c`)?
2. **Dynamic Scoping** (call-stack lookup)?

**(Part 2)** Given the class inheritance hierarchy `class A {}`, `class B inherits A {}`, `class C inherits A {}`, `class D inherits C {}`, and primitive subtyping `char ≤ int ≤ float ≤ double`:

1. Compute `lub(B, D)` and `lub(C, D)`.
2. Using Lecture 05 Slide 78's rule for `if e0 then e1 else e2`, what is the type of `if (flag) c_val else d_val` where `c_val : char` and `d_val : double`, and what is the type of `if (flag) objB else objD`?

**Answer:**

#### Part 1: Static vs. Dynamic Scoping

1. **Static Scoping (`symtab.c`):**
   - `g()`'s lexical parent is `globalScope`, so `return x;` inside `g()` resolves to global `x = 1` → `y = 1`.
   - After the inner `{ int x = 3; ... }` block exits, `return x + y;` resolves `x` to `f`'s parameter `x = 2` (in `f`'s scope).
   - `f(2)` returns `2 + 1 = 3`.
2. **Dynamic Scoping (call stack):**
   - When `g()` is called inside the inner block of `f()`, the most recent active declaration of `x` on the call stack is the inner block's `x = 3` → `y = 3`!
   - Then the inner block exits (popping `x = 3`), so `return x + y;` uses `f`'s parameter `x = 2`.
   - `f(2)` returns `2 + 3 = 5`.

#### Part 2: Subtyping & Least Upper Bound (`lub`)

1. `lub(B, D) = A` (smallest common supertype of `B` and `D`); `lub(C, D) = C` (since `D ≤ C` and `C ≤ C`).
2. By `O ⊢ if e0 then e1 else e2 : lub(T1, T2)`:
   - `lub(char, double) = double` (`char` implicitly promotes to `double`).
   - `lub(B, D) = A`.

---

## Part F: Debugging, Architecture & Extension Questions

### Q56. Spot the Bug in Flex Comments (`cminus.l`)

A student writes the following rule in `cminus.l` (adapted from `tiny.l`) to skip C-style comments:

```lex
"/*"    { char c;
          int prev = 0;
          do {
              c = input();
              if (c == EOF) break;
              if (c == '\n') lineno++;
              if (prev == '*' && c == '/') break;
              prev = c;
          } while (1);
        }
```

Find **two** bugs in this code.

**Answer:**

1. **Flex `input()` EOF return value:** In modern Flex (e.g., Flex 2.6.4 used in Ubuntu 22.04), `input()` returns `0` (NUL), **not** `EOF` (`-1`), at end of file. If a comment is unclosed at EOF, `c == EOF` never triggers, causing an **infinite loop**! It must check `c == EOF || c == 0` (or better, use a Flex start condition `%x COMMENT` with `<COMMENT><<EOF>>`).
2. **`char c;` vs. `int c;`:** If `c` is `char` (unsigned on ARM64 Mac/Linux!), comparing an unsigned `char` against `EOF` (`-1`) is **always false**, and on signed-`char` platforms, byte `0xFF` can be misidentified as `EOF`. Using `%x COMMENT` (Flex start conditions, Lecture 02 Slide 30) avoids both bugs cleanly.

---

### Q57. Spot the Bug in AST Line Numbers for Declarations (`cminus.y`)

A student writes in `cminus.y`:

```yacc
var_declaration
    : type_specifier ID SEMI
        { $$ = newDeclNode(VarK);
          $$->lineno = lineno;
          $$->attr.name = copyString(tokenString);
        }
```

What goes wrong when parsing:

```c
int
    x
    ;
```

**Answer:**
Both `$$->lineno` and `$$->attr.name` are wrong/fragile:

1. At the reduction of `var_declaration`, `lineno` is the line of `SEMI` (line `3`), **not** the identifier `x` (line `2`), and if Bison already fetched the next lookahead token on line `4`, `lineno` would even be `4`!
2. Worse, `tokenString` holds `";"` (or the lookahead token), **not** `"x"`!

- **Fix:** Capture `tokenString` and `lineno` into `yylval` (an `IdK` `TreeNode` created inside `yylex()` when `tok == ID`, preserved on Bison's stack), then copy `$2->attr.name` and `$2->lineno` in `var_declaration`.

---

### Q58. Spot the Bug in Semantic Analysis (`CallK` in `analyze.c`)

A student writes the `CallK` handler in `analyze.c` as:

```c
if (!validCall) {
    fprintf(listing, "Error: Invalid function call at line %d (name : \"%s\")\n",
            t->lineno, t->attr.name);
    Error = TRUE;
    t->type = Undetermined;
} else {
    t->type = sym->type;
}
```

Show a valid test case from `3_Semantic_Makefile_Testcase` (`test_3.cm`) where this produces an **extra wrong error**, and fix it.

**Answer:**
In `test_3.cm`:

```c
int x(int y) { return y + 1; }
int main(void) {
    int a; int b; int c;
    return x(a, b, c);
}
```

- The student's code sets `t->type = Undetermined` on the invalid call `x(a, b, c)`.
- Then the enclosing `return x(a, b, c);` checks `t->child[0]->type != Integer` (`Undetermined != Integer`) and erroneously prints `Error: Invalid return at line 12`!
- In `result_3.txt`, **only** `Error: Invalid function call at line 12 (name : "x")` is printed.
- **Fix:** Even when arguments mismatch, if `sym != NULL && sym->kind == FuncSym`, set `t->type = sym->type;` (the function's declared return type; if `sym` was implicitly declared/undeclared, `sym->type` is already `Undetermined`, which still catches `if (x())` in Project Overview Slide 84!).

---

### Q59. Debugging an Attempt to Do Type Checking via SDD Inside `cminus.y` (Lecture 05 Slides 43–49)

A student tries to eliminate `analyze.c` by adding type-checking SDD rules directly into `cminus.y` (following Lecture 05 Slide 46):

```yacc
fun_declaration
    : type_specifier ID LPAREN params RPAREN compound_stmt
        { st_insert(globalScope, $2->attr.name, FuncSym, $1->type, $2->lineno); }
    ;
```

Identify **three** bugs/problems this causes for C-Minus!

**Answer:**

1. **Bottom-up reduction order breaks recursion & parameter scoping:** In an LR parser, `fun_declaration`'s semantic action runs **after** `params` and `compound_stmt` have already been reduced! Therefore:
   - `st_insert` inserts the function name _too late_ — a recursive call inside `compound_stmt` (like `gcd(v, u - u / v * v)`) will fail as an undeclared function!
   - `params` and `compound_stmt` were parsed before the function's scope was even created (fixing this requires awkward Bison mid-rule actions `{ ... }` before `params`, which can also introduce LR conflicts).
2. **Return type unknown inside `return_stmt`:** When `return_stmt` reduces inside `compound_stmt`, the parser hasn't reduced `fun_declaration` yet, so it has no clean way to check whether `return expr;` matches the enclosing function's return type without extra global state + mid-rule actions.
3. **Violates clean separation & error gating:** If a syntax error occurs halfway through a function, SDD already emitted partial semantic errors and corrupted the symbol table; separating `parse()` from `buildSymtab()` + `typeCheck()` (using `traverse(t, preProc, postProc)`, Lecture 05 Slide 48) guarantees semantic analysis only runs on a syntactically valid AST.

---

### Q60. Design Extension: Adding `float` Type with Subtyping (`int ≤ float`) Across All Three Phases (Lectures 02–05 & Project 1–3)

Suppose the exam asks: _"How would you extend your C-Minus compiler to support a `float` type (with `float` literals like `3.14`, `int ≤ float` subtyping/implicit promotion in `+`, and explicit `lub` rules)?"_ Outline the exact changes across all three phases.

**Answer:**

1. **Phase 1 — Scanner (`scan.c`, `cminus.l`, `globals.h`, Lecture 02 Slides 12–13):**
   - Add reserved word `float` (`FLOAT`, `MAXRESERVED = 7`) and token `FNUM` matching RE `digit+ '.' digit+` (or Lecture 02's `int ('.' digits)`).
   - In `scan.c`, from `INNUM`, transition on `'.'` to a new state `INFLOAT_DOT`, require at least one digit into `INFLOAT` (if non-digit after `'.'`, emit `ERROR`), and loop on digits in `INFLOAT` until non-digit (`ungetNextChar()`, return `FNUM`).
   - Update `printToken()` in `util.c`.
2. **Phase 2 — Parser (`cminus.y`, `globals.h`, `util.c`, Lectures 03–04):**
   - Add `%token FLOAT FNUM`; extend `ExpType` with `Float` and `FloatArray`.
   - Extend `type_specifier : INT | VOID | FLOAT`.
   - Extend `factor` with `FNUM` creating a `FloatConstK` (or `ConstK` with `double fval` in `TreeNode.attr`, filled via `atof(tokenString)` inside `yylex()`).
3. **Phase 3 — Semantic Analyzer (`symtab.c`, `analyze.c`, Lecture 05 Slides 76–78):**
   - Update `symTypeStr()` for `"float"` and `"float[]"`.
   - Define the subtype ordering `Integer ≤ Float` and `lub(T1, T2)`:
     - `lub(Integer, Integer) = Integer`; `lub(Integer, Float) = lub(Float, Integer) = lub(Float, Float) = Float`.
   - In `analyze.c`:
     - `OpK`: for arithmetic (`+`, `-`, `*`, `/`), if both operands are in `{Integer, Float}`, result type is `lub(t1, t2)` (implicit `int → float` widening!). For relational ops (`<`, `==`, etc.), result remains `Integer`.
     - `AssignK`: allow `lhs.type == Float && rhs.type == Integer` (implicit widening `int ≤ float`), but **reject** `lhs.type == Integer && rhs.type == Float` (narrowing supertype → subtype requires explicit cast, Lecture 05 Slide 77!).
     - `ReturnK` / `CallK`: permit argument/return value type `T_actual ≤ T_expected`.
     - Array indexing (`IdK` with index): index must remain strictly `Integer`, while array base can be `IntegerArray` (yields `Integer`) or `FloatArray` (yields `Float`).

---

### Q61. Bridging Front-End to Back-End: C-Minus AST & Symbol Table → Control Flow Graph & MIPS Assembly (Lecture 01 ↔ Project 1–3)

Consider the C-Minus function:

```c
int clamp(int x, int lim) {
    int r;
    if (x < lim) {
        r = x;
    } else {
        r = lim;
    }
    return r;
}
```

1. List the symbol table entries and `Location` values produced by `symtab.c` inside scope `clamp`.
2. Draw the **Control Flow Graph (Basic Blocks)** for `clamp` (Lecture 01 Slide 37).
3. Write the corresponding conceptual **32-bit MIPS assembly** using Lecture 01's instruction formats (`slt`, `beq`, `j`, `lw`, `sw`, `jr`).

**Answer:**

1. **Symbol Table Entries (Scope `clamp`, `Nested Level = 1`):**
   - `x` (`Variable`, `int`, `Location = 0`)
   - `lim` (`Variable`, `int`, `Location = 1`)
   - `r` (`Variable`, `int`, `Location = 2`)
     _(On a 32-bit byte-addressable MIPS stack frame, each `Location k` maps to byte offset `k _ 4`from frame pointer`$fp`: `0($fp)`, `4($fp)`, `8($fp)`.)\*

2. **Control Flow Graph (Basic Blocks, Lecture 01 Slide 37):**

   ```text
            +---------------------------+
            | BB0 (Entry / Condition)   |
            |   t0 = (x < lim)          |
            |   if (t0 == 0) goto BB2   |
            +------------+--------------+
                   True / \ False
                       /   \
   +------------------+     +------------------+
   | BB1 (Then)       |     | BB2 (Else)       |
   |   r = x          |     |   r = lim        |
   |   goto BB3       |     |                  |
   +--------+---------+     +--------+---------+
             \                      /
              \                    /
            +--+-------------------+----+
            | BB3 (Merge / Exit)        |
            |   return r                |
            +---------------------------+
   ```

3. **Conceptual 32-Bit MIPS Assembly (Load-Store RISC, Lecture 01 Slides 33–40):**

   ```mips
   clamp:
       # BB0: load x (loc 0 -> 0($fp)) and lim (loc 1 -> 4($fp))
       lw   $t0, 0($fp)        # I-type: $t0 = x
       lw   $t1, 4($fp)        # I-type: $t1 = lim
       slt  $t2, $t0, $t1      # R-type: $t2 = (x < lim) ? 1 : 0
       beq  $t2, $zero, L_else # I-type: if (t2 == 0) PC = (PC+4) + offset*4

   L_then:                     # BB1: r = x
       sw   $t0, 8($fp)        # I-type: r (loc 2 -> 8($fp)) = x
       j    L_end              # J-type: unconditional jump to merge block

   L_else:                     # BB2: r = lim
       sw   $t1, 8($fp)        # I-type: r (loc 2 -> 8($fp)) = lim

   L_end:                      # BB3: return r
       lw   $v0, 8($fp)        # I-type: load return value r into $v0
       jr   $ra                # R-type: return to caller (PC = RF[$ra])
   ```

   - Notice how every Front-End phase directly enabled this Back-End output:
     - **Scanner** tokenized `if`, `<`, `x`, `lim`, `r`, `return`;
     - **Parser** built `FuncK` → `IfK` (`OpK(<)`, `AssignK`, `AssignK`) → `ReturnK`;
     - **Semantic Analyzer** verified `x`, `lim`, `r` are declared `int`s, checked `x < lim` yields `int` (valid `if` condition) and `return r` matches `int` return type, and assigned frame `Location`s `0, 1, 2`.
