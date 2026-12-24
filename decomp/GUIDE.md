# How to decompile a unit

Goal: readable C++ that Factor 5 could have written and that does exactly what the game's code does. Run everything
from the repo root with `.venv/Scripts/python`.

1. `tools/brief.py FIRST LAST` writes `build/brief/FIRST-LAST/` (functions, annotated instructions, callers, data). Read
   `asm.txt` in parts. More background on many functions: the comments in `config/symbols.txt`.
2. Work out what belongs together: a source file's functions are next to each other, and so is its data.
3. Write `include/<Area>/<Unit>.hpp`, `src/<Area>/<Unit>.cpp` and `config/names/<Unit>.txt` (`ADDRESS Name   # what it
   does, how you know`). `Area` is `Game`, `Engine` (rendering, math, files), `System` (heap, paging), `Musyx`, `Sdk`.
4. `tools/check.py <Unit> --jobs 3` until nothing is WRONG; `--diff NAME` writes both versions' instructions to
   `build/diff/`.
5. `tools/match.py <Unit>`: the same source through the game's own compiler (CodeWarrior GC 1.2.5, `-O4,p`), compared word
   for word. `--diff NAME` shows both side by side. The goal is `matching`: it proves types, order and inlining too, and
   needs no test runs. Leave a function `equivalent` when it won't match after a fair try.

## Matching

- The code must compile with both compilers, so it is C++ of 1998: no `auto`, `constexpr`, range `for`, `static_assert`,
  `alignas`, member initializers, `enum X : type`, `enum class`, braces to make or return a struct, or `__builtin_*` without
  an `#ifdef __MWERKS__` alternative. Local variables may still be declared anywhere. `nullptr` works.
- `cmpwi`/`cmplwi`: signed or unsigned. `extsb`/`extsh`/`clrlwi`: the width and sign of a variable or cast. The same
  instructions with other registers: another order of declarations, or a variable more or less. The same loads and stores
  in another order: another order of statements. A whole function too long or short: inlining. The compiler inlines only
  `inline` functions and methods defined in their class.
- A field an earlier reader took for `s32` may turn out `u32` here. Fix the header, then rerun every unit using it.
- `"mwcc": ["-option"]` in a unit's `.json` adds compiler options for the whole unit, only when several functions show it.
  `"compiler": "1.1p1"` takes another version of the compiler, `"sinit": "7FD78EA0"` says where the unit's static
  initializer is, so that match.py compares it.
- Paired-single code (`psq_l`, `ps_*`, `fsel`) comes from the original's inline vector functions, written in assembly.
  They are in `include/Engine/Vec.hpp` (`VecSub`, `VecDot`, `FClamp`, ...) and match: call them. "Vector code" in
  `config/matching.md` tells which sequence is which. A new one goes there, with the same float math for clang.
- `config/matching.md` lists what source makes what instructions. Read it before the first function.
- Exact matches found by odd code (`do { } while (0)`, unused variables, `register`) are worth less than plain code that is
  equivalent: don't.

## Names

- A function is found by its C++ name: `fn_7FC46940`, or a name listed in `config/`. Data likewise: `lbl_7FDE8000`.
  Methods are `Class::Method`. Name something only when you know what it does; otherwise keep `fn_`/`lbl_`.
- Overloads need different names. Small data reads as `lbl_8009xxxx` at `r13`/`r2`; write constants as literals.

## Rules

- The instructions decide. Constants, signedness, evaluation order, NaN behavior (`!(a >= b)` is not `a < b`), the
  width of loads and stores and the order of writes to hardware (0xCC00xxxx) all count.
- Real structs with fields, checked by `CHECK_SIZEOF`/`CHECK_OFFSETOF`. Unknown fields are `x1c_` (the offset). Raw
  offset casts only for objects nobody has described yet, with a comment.
- Don't use C++ `virtual`: this compiler's tables have another layout (two extra words first, and the pointer to the
  table sits where the class first needed one). Write the table as a struct of function pointers, as in
  `include/Game/Craft.hpp`: `struct XTable` with one entry or `u8` gap per line, the first argument always `X*`, a field
  `XTable* mTable` in `struct X`, and one-line methods for the calls. `match.py` turns exactly this form into real virtual
  functions, so those calls match (`lwz r12,...(rN)` twice).
- Declare the functions you call with their full argument lists, read from what they use: the checker logs and compares
  only the arguments you declare.
- No inline assembly outside `include/Engine/Vec.hpp`, no instruction listings in comments. A function that is paired-
  single code from start to end (the matrix functions) is written as plain float math.
- Comments are short and say what the code can't. Mark guesses as guesses.
- `untested` and `partial` are honest results. Never bend code, types or settings to turn a grade green. Leave a
  function out rather than write something you know is wrong.
- `<Unit>.json` next to the .cpp may hold `opt`, `flags`, `types` (`{"Struct": {"mField": [low, high]}}`, only for values
  the game really keeps in that range) `args` (`{"function": {"2": [low, high]}}`: the real
  range of its second parameter), `globals` (`{"lbl_...": [low, high]}`, for an index into
  a table), `quantizers` (`{"7": 3589}`), `finite` (`true`: no infinities or NaNs; only for functions that were assembly), `calls` (how many calls a run may make, 400 if not given), `steps` (instructions a run may take, for long loops), `lists` (`{"function": 1}`: fills
  the array of its first parameter, returns how many; its argument 1, counted from 0, is the room), `expanded` (names the
  game has only inside their callers) and `skip` (`{"function": "reason"}`).
- Data whose fields must agree (lists, counted arrays) may need a builder: write it in `<Unit>.py` next to the .cpp, as
  the ones in `tools/shapes.py` (its head explains them; `shape`, `struct` and `random` are there without an import). It
  runs for that unit only, after the shared one for the same class.
- When the two versions differ, the checker runs the game's function again with other leftovers on the stack and in the
  registers. If it then disagrees with itself the run is left out ("depends on leftovers").
- Don't copy code whose license doesn't allow it. The MusyX decompilation is MIT (keep its notice); the SDK sources in
  other projects are not ours to copy.

## For the port

- Special registers in assembly (`mfspr`, `mtspr`: quantizers, the locked cache's transfers) need the same in the `#else`
  part, with `__builtin_ppc_mfspr`/`__builtin_ppc_mtspr`; the port checks that none is left out.
- What the game's compiler makes by itself (static initializers, destructors) needs a function of its own for clang, under
  the game's name for it: `__sinit_ObjPilot_cpp`, `ObjectRegistryDtor`.
- A variable that `config/statics.txt` only guesses (`?`) or lacks goes into `config/statics_hand.txt` once the game's code
  shows where it is. Its first value isn't compared by `check.py`: compare it with the game's data.
