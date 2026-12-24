# Rogue Leader decompilation

C++ that does what the code of *Star Wars Rogue Squadron II: Rogue Leader* (GameCube, USA, GSWE64) does, written from
the game's own instructions and checked against them. [Red Two](../README.md), the PC port, runs it.

It includes no assets from the game: checking it, as building the port, takes your own disc. Red Two's MIT license covers
the port, not this folder: the game is Lucasfilm's and Factor 5's. The files of zlib (`Adler32`, `Inf*` and `ZUtil` in
`src/System`) are under its license (`include/System/ZlibInflate.hpp`); MusyX's names were found with the help of
[MusyX's own decompilation](https://github.com/AxioDL/musyx).

To build the port from it you need nothing of the below: see "Building" in [Red Two's README](../README.md).

## Setup (to work on it)

- `orig/main.dol`: from your own disc (git-ignored).
- MSYS2 clang (`CLANG`, `CLANGXX` to choose another), Python with `capstone` in `.venv`. All of this is run in this folder.
- `sh tools/engine/build.sh` builds the test engine.

## Tools (`.venv/Scripts/python tools/...`)

- `check.py [unit]`: compiles the units with clang for PowerPC and grades every function by running the game's version and
  ours on the same made-up data. Its help explains the grades, which a full run writes into `config/grades.json`. They are
  strong evidence, not proof. The port takes only functions that passed, and the two in `config/accepted.txt`.
- `match.py [unit]`: compiles the units with the game's own compiler (not included) and compares the instructions word for word.
- `brief.py FIRST LAST`: what is known about a stretch of code, to write a unit from.
- `progress.py`: how much is done. `selftest.py`: plants bugs and sees that `check.py` notices.

`GUIDE.md` has the method and rules. `config/functions.tsv` lists the functions (address, size), found by Red Two's
recompiler; `config/symbols.txt` and `config/names/` hold the names, all of them ours: the game has none.

## State (2026-12-24)

Every function is written: 7,710 of 7,714 pass, 99.87% of the code. 7,136 of them come out word for word with the game's own
compiler and are proven. 286 are small thunks that the compiler makes by itself, which `match.py` can't pair by name. The
others differ in registers, order or stack places as far as the test runs, a symbolic comparison and reading show; code with
paired singles is written as plain float math, so its last bits can differ.

Not fully tested, only read: DebugPrint and FurnitureMakeAll (`config/accepted.txt` says what isn't reached), TrkAccessFile
(reached in part) and OSInitAudioSystem (not run).

Red Two runs 7,637 of its 7,760 functions from here (`../tools/decomp.py`; 76 of the rest are only labels inside functions).
It takes what clang makes of the source, so what only the game's compiler sees is missing there: see "For the port" in
`GUIDE.md`.

## Known so far

- The compiler was Metrowerks CodeWarrior for GameCube, 1.0 to 1.2.5 (these make the same code of what was compared so far;
  1.1p1, 1.3 and later don't), with `-O4,p`. `toolchains/mwcc` holds it (git-ignored): `GC/*` of decomp.dev's
  compilers_latest.zip.
- The program is two: the system half at 0x80003100-0x8005C360 (SDK, MusyX, C library, heap) and the game proper at
  0x7FC00000-0x7FD9E2F0, stored inside the first. r2 = 0x8009EA20, r13 = 0x8009ADA0.
