# What source makes what instructions (CodeWarrior GC 1.2.5, -O4,p)

Collected while matching the first 210 functions. Add a line when you find something new; keep it general.

## Types
- `cmplwi rX,0` on a value: `u32` or a pointer; `cmpwi`: `s32`/`int`/enum; `clrlwi.`: `bool` or `u8`.
- A plain enum holding 0xFFFFFFFF compares signed. For handles use an unsigned typedef and a `const`.
- `addis r0,rX,0; cmplwi r0,0xffff`: a 32-bit variable against 0xFFFF; plain `cmplwi rX,0xffff`: a `u16`. `addis r0,rX,1;
  cmplwi r0,0xffff`: unsigned against 0xFFFFFFFF.
- No `clrlwi`/`extsb` before a call or an and/or: the parameter is `int`/`u32`, not `u8`/`s8`. `u16(n)` on a u32 emits
  `clrlwi`, `(n & 0xFFFF)` does not. `u8(float)` gives `fctiwz` alone, `u8(s32(float))` adds `clrlwi`.
- `int x = u8field; if (x)`: `cmpwi`; `if (u8field)`: `cmplwi`.
- A field loaded again with no store or call in between is `volatile`.
- Two loads, then two stores: one 8-byte struct assignment. Load, store, load, store: field by field.
- `lwz r0,off(rB)` for the test and `addi rP; lwz 0(rP)` for the `++` after it: the counter is `volatile`. The same reloads
  of a local array around a store to a global: the array is `volatile`.
- `addi` where `mr` is expected (or the reverse) and the epilogue's `lmw`/`lwz` swapped: a small parameter is `s32`, not `u8`.

## Conditions and results
- `cond ? 0 : 1` as an integer: `li / b / li`. `x != 0` as a value: `neg/addic/subfe`; `!x`, `x == 0`: `cntlzw/srwi`. An
  unused `neg/addic/subfe` is an inlined helper's ignored `return old != 0`.
- An `extsb` too many on `c ? *p++ : 0`: write `'\0'`, so that both sides are `char`.
- `if (a && b) return true; return false;` branches to a shared `li r3,0`; `return a && b;` is longer. `if (a > 1) return
  false; return true;`: two `li/blr`; `return a <= 1;`: arithmetic.
- One `li r3,0` at a shared end: nested ifs. Each early `return false` makes its own `li r3,0; b end`.
- `beq over; b end` where the game has `bne end`: split `if (a || b) return;` in two.
- `x == 0 ? A : B` and `x ? B : A` differ in block order, as do negated ifs: read it from which branch falls through.
- `mr.`/`or.` and a branch: an assignment in the condition, `if (!(p = f()))`. `if ((x -= dt) < 0.0f)` compares the register,
  two statements store and load again.
- `cmplw` keeps the source's operand order. `cmplwi x,N-1; ble` is `x > N - 1`, not `x >= N`.
- `cmpwi 1; beq case; bge end; b end; b end`: a switch with cases 0, 1, 2 where 0 and 2 only break. A chain that joins in
  one register used one result variable. A statement repeated in every case stood in every case.
- `v = on ? a | b : a & ~b`: one shared store; if/else with `|=`, `&=`: a store each.
- A default: `if (!done) done = Default;`, not `?:`.
- `stw` of a new value after its `cmpwi`/`cmplwi`: the store stood in the condition, `if ((p->mNext = q) != nullptr)`,
  `if ((g.mCount = s32(x / 4.0f)) <= 0)`. `x / 4.0f` becomes `* 0.25f` with other registers than `* 0.25f` written out.
- A switch on results where one value branches past a body that all its neighbors take: the neighbors are listed, it isn't.
- `li r3,0 / li r3,1` straight into the register of the next use: if/else assignments; `?:` goes through another one.
- `mr` or `addi rN,rM,0` after a load that is then tested: assign inside the condition, `if ((id = nodes[n].mData) != kNone)`.
  The same cured swapped registers of `prev` in an unlink function and its callers (Game/ObjectRegistry: ListRemove). The copy
  after the test: test the number, cast it to a pointer inside the block.
- `fsel x,f0,x,low; fsel x,f4,x,high` in place in memory: `FKeep(&value, low, high)`. A smallest of three with an `fmr`
  between: `c = Smaller(x, y); c = Smaller(c, z);` with a helper of two returns.

- A field in an `if / else if` chain loaded again for each test, without stores between: every second test reads it through an
  inline getter, `if (Phase(p) == 1) ... else if (p->mPhase == 2) ... else if (Phase(p) == 4)`; the getter returns `s32`, which
  also gives `cmpwi` for a `u8` (FlockUpdate).
- `cmpwi r3` where the game has r0, and the field tested just before it in r0 instead of r4: the global behind the `&&` is read
  through an inline getter, `Mission() == kMissionDs1` (FlockUpdate, 13 words).
- `mr rN,rObject` kept beside the object, then `mr r3,rN; lwz r12,0x80(rN)`: two pointers, `T* const a = object;` outside of the
  `if`, `T* const b = a; b->mY += a->Get();` in it (FlockMoveMemberLevel).

## Loops
- An eightfold unrolled fill with `mtctr`/`bdnz` and an `andi. n,7` rest: the counter is `int` where the limit is unsigned
  (`int i; i < pool->mCount`). An unsigned counter gives `addi n,-8` and a check for overflow.
- `addi rP,base,off` for an array just before a loop that indexes it, not at the first use: a local pointer set there.
- Test at the top with a `b` back: `for (;;) { x = f(); if (x) break; ... }`. Test at the bottom: `while`.
- `while (i < N && cond) i++` stays a loop; `for` with a constant N and `break` is unrolled. A small counted loop with a
  constant start in sight is unrolled; `i = count = 0` (chained) hides the constant.
- `a[n++] = x` may keep a copy of the old n; `a[n] = x; n++;` does not.
- Unrolled clearing loop with swapped registers: write the loop in the function instead of an inline helper, or reversed.
- A fully unrolled loop that still tests its start (`li r0,0; cmpwi r0,16; bge`): the counter is `long`, not `int`.
- `li i,0; lwzx r,base,i` next to a separate count: two variables counting the same, one for the index.
- `x -= dt` on an array with a counter, `addi rP; addi rI` before the call at the loop's end: `a[i]` with the index, `i++`
  before the last statement. A pointer walking along gives `addi r0; mr` for its start.
- An unrolled clearing loop with `li r0,N; slwi; addi off; stwx` for each element: the index was turned into an enum,
  `u32 i; a[Role(i)] = 0`. Through addresses set up first (`addi r6..r10`), twice: it calls an inline method, `list[i].Clear()`.
- A `u32(float)` limit worked out on every turn, not unrolled: `while (i < u32(count))` with `i++` inside the expression.
- `addi r30,r5,0` for a copy that should have merged: chained, `count = kept = Min(a, b);`. A counter copied from another zero:
  the counting loop is an inline function that returns the count.
- One zero for a loop's counter and the fields cleared before it (`li r24,0; stw r24`): one `int i;` for all loops, at the top.
- `addi rTo,rOut,0` as the first of all, `to += 32` at the end, registers one off everywhere: `u8* to = out + n * 32;` in
  the loop (Game/Overlay, OverlayUnpack). Written with `to += 32` the copy ranks lower.
- An element loaded again right after the condition tested it: the table is `volatile`.
- `li r0,0; slwi r0,r0,2; add rP,base,r0` before a loop whose counter is a register of its own: two variables, chained,
  `u8 i, gun; for (gun = i = 0; i < 2; gun++, i++) bone = table.Get(gun);` (NsfFire, the lasers of the craft). There also: `u32
  kind;` and `s32 bone;` once at the top for all cases; bones by index in the first case, by an accessor in the others; a
  local `const Cockpit* cockpit` before the bone where `lwz r5,0(lasers)` comes before `slwi r4`.
- `li r0,0; slwi r0,r0,2; add rP,base,r0; li rI,0`, and `rP` and `rI` counted up apart (the fire loops of the craft): the
  index of the table is a `u8` of its own, started last in the chain: `for (gun = i = 0; i < 4; gun++, i++) t[gun]`. Two
  pointers there: two such indices, one for each row.
- `li r0,0; slwi r4,r0,2; ...; add rP,base,r4; li rI,0; b cond` before a loop over a table (every craft's Fire function): two
  chained counters, `u8 i, gun; for (gun = i = 0; i < 3; gun++, i++) { bone = kGuns.GetCockpit(gun);`, the table read through
  a method that takes a `u8`, `s32 bone;` at the function's top, the camera asked with `GetCraftCamera()->InCockpit()`
  (Game/BWingWeapons, BWingFireIons).
- `li rI,0; mulli r0,rI,size; add rP,base,r0` before a loop, the zero not folded: the elements are written by the full path
  every time, `groups[i].mCount`, not through a `group = &groups[i]` (Game/GlowLights, GlowLightsOpen). The reverse, a base
  that is itself counted up: `sprite = &gSprites[i]` inside the loop, after the first use of another array (GlowsDraw).
- A branch from before a loop, or from a later `case`, into it: a `goto`; the variables between are declared ahead of it.

## Addresses
- `lwz n,off(base); addi rP,base,off; cmplwi n; ... stw n+1,0(rP)`: the count in a local, then a pointer to the counted array,
  then the test; the item by the full path, the new count through the pointer (Engine/ModelPackage, ShadowPoolAsk).
- `addi rP,base,off` before `lwz off(base)`: `T** list` as a helper's parameter with `if ((p = *list))` as its first statement.
- Globals of 8 bytes or less go through r13, larger ones by `lis/addi`. Neighbors reached through r13 are separate variables.
  `lis/addi` and then `lwz 0(r)`: the first field of a larger struct, not a lone pointer.
- Several .bss globals of one file are reached from one shared base; one with its own `lis/addi` in the same function belongs
  to another file (`extern`). This shows where a source file ends (Game/Level, LevelInstances, LevelResources).
- Two bases for two globals and the pointers to one of them in the higher registers: the body is an inline helper that got
  the address, `Add(&gNodes, object, id)` (LevelObjectAddInstance).
- One base register for a global kept across calls and loops: the variable is defined in this .cpp (`Type gThing;`), not
  `extern`. All string offsets off by the same amount: data defined earlier in the file is missing.
- Write the whole path every time (`p->a[p->i].b = ...`) when the game reloads; a value kept in a saved register is a local.
- `&table[a].entries[b]` adds both offsets first; `group = &table[a]; &group->entries[b]` one after the other. `base + x +
  i * size` is not `base + (x + i * size)`. `sthx` comes from `T* p = &a[i]; p->field = v;`. `&s[strlen(s) - 5]`: `add`, then
  `addi`; `s + strlen(s) - 5`: the reverse.
- `addi r3,r3,8; lwzx` instead of `add; lwz 8(r3)`: an inline helper indexes the array itself.
- The same for `list[i].mFlags` when `&list[i]` follows: the first read is a method of the element, `list[i].IsUsed()`. The
  type of a getter's index counts too: `s32 slot` and `u32 slot` give `addi; lfsx; lwzx` with swapped registers.
- The right operand of `|` and `+` often comes first; `x = A; x |= B;` forces A first. The same float constant loaded twice:
  separate statements.
- Offsets from one bss base that run past the end of a global struct: a `static` inside the function, laid out after it.
- `add r4,r4,r5; lwz 0(r4)` for `a[i]` used twice: a reference, `T& x = a[i];`. `lwzx`: the element itself.
- `lis r; lwz off(r)` for a global's field: the expression stands in the function (a macro is fine). An inline helper keeps
  the address: `lis; addi; lwz 0(r)`.
- `add r3,offset,base` instead of `base,offset`: an integer sum turned into a pointer, `(T*)(offset + u32(base))`.
- Every use of `&gThing.mPart` takes other registers than in the game, in a loop: `Part* part = &gThing.mPart;` as the loop
  body's first line. Then leave one use written out as `&gThing.mPart` if the swaps move elsewhere (all frame loops in
  Game/GameModes: only fn_7FC82774's argument).
- A global's address kept in the frame, or all saved registers one off: a branch of its own has a local pointer to a global
  that the rest of the function names directly.
- Values in memory not read again between writes to 0xCC008000 (the graphics chip's pipe): `volatile GXFifo gGxFifo :
  0xCC008000;` (CodeWarrior only, see Game/Loading.cpp), not a cast of the number.
- An `extern` of unknown type: 8 bytes or less make it r13's, so give the struct a size that fits the game's addressing.
- Globals reached from a base 12 bytes before the first one: the global's class has a destructor, and the compiler keeps its
  12-byte node there. The static initializer and the destructor of its arrays come out by themselves.
- `a[x].next = b` read back without a reload: one chained assignment, `first = links[links[slot].mPrev].mNext = ...;`. Two
  fields set to one constant in other registers: chained too, the last stored one first, `p->mNext = p->mPrev = kNone;`.
- The slot number computed before the object is loaded (`u32 slot = ...; object = objects[slot];`) in a walk that others
  expand: it can fix registers only in the callers, so compare those too.
- Data is compared by address only: for a `switch` read check.py's note on the jump table even when match.py says match.
- `T a[2] = {...}` goes to small data (r13), `T a[] = {...}` to .data with the shared base.
- `extern const u8 a[N] = {0}` lands in .data, `static const` in .rodata. A base for .rodata set up at the function's start
  shows that the arrays belong to this file; `{0}` for CodeWarrior alone does, with the contents left to the game.
- `lwz r3; slwi r0; add r3,r3,r0; lwz 8(r3)` for one use of `list[n].field`: `(list + n)->field`, written out.
- `(used + size + 31) & ~31` with 31 added to size before used: without inner brackets, `used + size + 31 & ~31`.
- One base for a global in a loop and after it: an inline helper gets it from an inline getter, `Stop(TheRumble())`.

## Registers and the stack frame
- A frame 80 bytes too big (a Placement and a Vec3): a dead branch, `const u32 bone = 0; if (bone) {...}`, whose locals still
  count (Game/Nsf, NsfCockpitReset).
- An address or value read into its register too early and kept (`lwz r3,off(r3)` before a division's operands): a chain of
  plain locals in the order of the loads, `f32 part = ...; f32 most = 1.0f; f32 full = ...;` then the inline minimum.
- A helper called as an argument of an inline setter gives 4 to 8 bytes more in the frame when it is itself wrapped in a small
  inline (`MissileKind(craft)` around `CraftWeaponSlot(craft)`, Game/SkyhopperWeapons).
- `neg; subic; subfe; clrlwi` for a `bool` returned from a byte: `return !!x;`, not `x != 0`.
- "2 words" left where --diff shows no difference: a constant one bit off. Write the float with nine digits.
- An array 4 bytes too high on the stack, the frame itself right: declare one of the small locals (a swap's temporary) above
  the array, outside the loops.
- `if (p) f(p); if (p) { ... }`: the first test belongs to an inline helper that gets p, prepares it and returns it.
- `fmuls` with the operands the wrong way round and no order of the source helps: a helper `Mul(a, b)`. A value squared and
  scaled in its own register: `x = field; x = k * (... x * x ...)`.
- `fsel` into x itself and x loaded again later: FClamp works in place on its parameter.
- `addi r3,p,4` before the test that returns it: `found = &p->mPart; if (kind == n) return found;`.
- Locals take saved registers from r31 down in order of declaration, parameters the lowest. Swapped registers: declare at the
  top in another order and assign later. A derived value next to the parameters: the parameter was reassigned.
- Arrays and structs on the stack: the first declared is highest. One buffer shared by two branches was declared once on top.
- The frame counts variables even when they live in registers: each inline helper's parameters and locals take 4 bytes each.
  Too big: a macro or direct code instead of a helper, one `int i` for two loops. Too small: a helper or accessor is missing
  (`p->GetA()->GetB()` about 4 slots). A gap of 0x30: an `Mtx34` whose code was removed.
- A frame hundreds of bytes too small in a big switch: each case read a field (`object->mId`) through an inline getter, 4
  bytes each (Game/Level, LevelObjectSpawn). A `const f32&` parameter makes an inlined helper load the variable again.
- An inlined helper's result 4 bytes below an array that should be lowest: `if ((p = Find(x)) != nullptr)` with `p` declared
  before, not `T* const p = Find(x); if (p)` (Game/LevelResources, LevelGroupSpawn).
- Frame right, but the slots inside it 4 off: one local more or less. `if (a) x = b; else x = c;` keeps a slot that
  `const f32 x = a ? b : c;` does not; a getter adds one below, a local one above.
- Swapped float registers around a division or a `b - a`: the operands came from accessors (`craft->GetData()->GetRate()`).
- A constant one unit off in its last digit: a sum or product of rounder numbers, each rounded (`x * 1.3`, then `+`).
- `x / 2.0f` loads x first and then 0.5; `x * 0.5f` the constant first.
- Three `a + t * (b - a)` whose loads, differences and products come in layers: all three are arguments of an inline setter,
  `VecSet(&out, Lerp(...), Lerp(...), Lerp(...))`; assigned one by one they come one after the other.
- `lfs f7; fcmpo x,f7; fneg f5,f7; bge`: a helper that makes the other limit itself, `Bound(x, low)` with `high = -low`.
- A field read again between a test and `|=`: the test is an inline helper with the bits, `HasStatus(craft, 0xC)`.
- `up * up` in the return value's register from the start: `up *= up; return up;`.
- A compare whose result nothing uses: a dead local, `if (x < 0.0f) flag = true;`. An empty `if` leaves nothing.
- `neg/addic/subfe; clrlwi` before a call is a getter's `u32` given to a `bool`; without it the parameter is `u8`.
- Every call of a getter on an object takes its own 4 bytes: `craft->GetId()` where `craft->mId` is a slot short.
- Only the offsets of the stack slots differ: read the same thing through the same accessor at every place, in the helpers
  too (`manager->GetCraft()`, `GetCraftCamera()->InCockpit()`), and compare again before trying anything else.
- `x - 0x20` and `x` computed in the target register instead of a copy after them: try the helper's result as `u32`.
- The constants of two starting boxes stored one by one: assignments; copied by words from data: `Vec3 v = {...}`.
- Same code, but pointers and counters swapped in a loop: the body was an inlined `static inline` helper.
- A parameter in a higher saved register than the first local: it is a `void*` cast to a local declared first.
- 8 bytes too many after a helper returning `s8`: keep its result in an `int`.
- Two volatile registers swapped all through a function: a `switch` or `?:` in a small helper; write it out with assignments.
- 4 bytes for each use of an accessor inside an index (`t[Phase()]`), none for `const s32 phase = Phase()`. Structs declared at
  the top and assigned later keep such slots below them.
- 8 bytes too many in a thread's function: it takes no parameter (`void* Run()`, cast when the thread is made).
- Unrolled byte copies with the frame a few bytes short: each byte was read through an inline accessor (`At(value, i)`).
- Only the frame is 8 bytes short: a helper's own local counts too, `const T* p = Get(); return p->IsMode(n);` where
  `return Get()->IsMode(n);` is one slot less for each call. A helper called for its effect may return a value as well.
- `cmpwi` on a `u8` global: read through an inline getter that returns `s32`.
- A constant loaded into one float register and copied to the next in every branch (`lfs f5; fmr f1,f5`): an inline setter of
  both values, `SetPair(&a, &b, F(1), F(5))`. `fadds f1; fmr f30,f1` before a call with it: the sum is an inline's result.
- With `-inline auto` a plain function defined above (`F(craft, 6)`) counts 8 bytes in the frame for each use, the table
  read directly none (Game/CraftHits).
- `beq end` at a function's start, not `bne; b end`: the body is inside `if (!(a || b)) {...}`; the other: `if (a || b) return;`.
- A helper of the headers called (`bl VecSub`) instead of expanded: it is three inline functions deep. Clang gets
  `[[clang::noinline]]` on that statement (under `#ifndef __MWERKS__`), so that check.py sees the call as well.
- A returned struct copied twice, the last copy only read: a helper takes it by value, `Push(&v, normal, its)`.
- `lfs f1` before `r3` is set: the float is the first parameter; after it: the pointer or integer is.
- A constructor that keeps the object on the stack (`stw rN,8(r1); lwz r3,8(r1); bl base; lwz rM,8(r1)`): a real
  `X::X()` whose base class declares both a constructor and a destructor. `operator new` of the class only declared, not
  inline: `or. r30,r3,r3`.
- A destructor called by hand: `X* f(X* p, s16 how) { if (p) { ...; BaseDtor(p, 0); if (how > 0) Delete(p); } return p; }`.
- `lbz; extsb.; bne` around the set-up of a constant: a local `static` with a run-time value; an `extern s8` flag and an `if`
  in a `static inline` that returns it give the same.
- `if (!Near(a, b, c))` with two instructions before it swapped: one of the arguments came from an accessor (`x.GetTo()`).
- Two float registers swapped after `return c ? a : b;` in a helper: `if (c) return a; return b;`.
- Pointers swapped around one call: put its arguments in locals just before it (`File* file = r->mFile->mFile; const s32 at
  = start + offset;`); one of the two alone is not enough.
- `FAbs(f()) > FAbs(g())`: the right call runs first. Written with two locals the calls trade places.
- Calls inside an argument list run from the last parameter to the first, so their order gives the parameters' order:
  `f(p, G()->a, G()->b, &G()->place)` calls for `place` first and keeps it in the lower register. Floats don't show their
  place among the pointers any other way.
- `cmplw` loads its second operand first, into the register the pointer was in, all through a long function: that operand
  comes from an accessor (`view->mSeat == craft->GetId()`), and the global through one too (`lis; addi; lwz 0(r)`).
- `lis r3; lwzu r5,off(r3)` before a global is read several times: each read is written through its accessor.
- Two float products in swapped registers, or the constant loaded after the field in `0.0f != p->x`: one operand came from
  an inline accessor.
- 8 bytes too few in the frame, with an int turned into a float: the float was a local, `const f32 held = Button(mask);`.
- A result kept in a saved float register over the last call for no reason: the local is declared at the function's top.
- One pointer for the first field directly and the others through `addi rP`: `const T* v = &p->field;` in the block, then
  the helper. A field loaded again after a call, not kept: the call's result was put in a local first.
- `if (!(x < c))`: `blt` alone; `if (x >= c)`: `cror` and `bne`.
- `lfs f2` before `lfs f1` for a call: the call stands in an inlined wrapper of the same arguments. It adds slots as well.
- Copy loops at a function's end: `s32 i; s32 count; T one; s32 result;` at the top, assigned later; the value passes through
  `one`. Two volatile registers swapped in a loop: `int i;` declared before the other local.
- Two `clrlwi` of one handle, one compared and one kept: `u16 node = handle & 0xFFFF`. A `u16` out-parameter 4-aligned on the
  stack is in a struct.
- `lfs f31,x; fmuls f31,f31,f31`: `f32 w = x; w *= w;`. The same shape for `low = k * (low * low)`: load, then compute into it.
- A division's float registers: `if ((way = to - from) != 0.0f)` with `to` in a `const` local.
- `or. r0,rA,rB; bne` for two flags: `!(a | b)`. `lfs; fsubs; fcmpo; stfs` with one load: `if ((x -= dt) <= 0.0f)`.
- `if (c) return 0.0f; return x;` takes 8 bytes less than `?:`. Loads and stores of two calls' results mixed: both in
  `const f32` locals before `FAbs(last) - FAbs(now)`.
- Two saved registers swapped around a call: give both values to a static inline helper, in the registers' order.
- Floats of two blocks in the same registers and a frame one slot too big: `f32 x, y, w, h;` for both at the top; `if/else`
  instead of `?:` then decides which of them comes first (Game/Overlay, OverlayDraw).
- Only the frame differs, tens of bytes too small, in a function full of `p->mX`: replace every read (not the stores) by a
  getter in one go, then look; single ones often change nothing (Game/ChaserView, ChaserViewUpdate: 0x58 to 0x98).
- `mr r3,rN` where the game has `addi r3,rN,0` for the first argument of a call after a store: cast the pointer in the call or
  in a helper of the whole call, `IsIn(craft, kind)`, not in a helper that only casts.
- A field loaded again after its own test: `if (p->GetState() != kA) p->mLast = p->mState;`, the getter in the test only.
- `addi rX,base,off; lwz 0(rX)` in a loop: an accessor that returns a reference (`T& At(i)`, `const u32& Count()`); `lwzx`: a
  getter by value. Several copies `addi rN,rM,0` of one address before a loop: each use went through its own accessor.
- `i * n` computed before an inner loop: its variable is declared outside the loop and assigned inside.
- Two tables stored at one offset by a constructor with its base expanded: write both through one `u32*` local.
- The craft's Create functions, and any `new X` that sets a class's own tables before its parts' (`stw` to +0x80 and +0x1A0
  right after `bl Craft::Craft`): this compiler sets tables of a class with virtual functions last, so describe the object as
  the constructor sees it, `struct NewX { Craft mCraft; parts...; NewX() { SetCraftTables(&mCraft, table); ...; } }` with
  `operator new` only declared, the missiles as `NewMissiles`, and the lasers through a local: `XLasers* lasers = &mLasers;
  LasersInit(lasers, &mCraft);` (13 words became 0). The function returns `&craft->mCraft` (Game/XWing, XWingCreate).
- `addi rN,base,off; stw 0(rN)` for a second table where the game has `stw off2(base)`, in a destructor: one of the two stores
  goes through the whole object, `SetTable(craft, 0x870, a)`, the other through the part, `SetTable(&craft->mLasers, 0xA4, b)`.
- An inlined test of a global's field for two values keeps its order of loads around a call: read the field into a local
  first, `const s32 mission = gGame.mMission; switch (mission)` (Game/TieWeapons, IsVaderMission inside TieTypeFire).
- Four `li` before the four stores: an inline setter with four parameters.
- A frame 0xA8 too small in a function that works on `list[i]` all through: every read and write through getters and setters
  of the item, and those of what it points to through its own (`GetOn(i) { return mEffect->GetOn(i); }`): Game/Rumble,
  RumbleUpdate. Change one kind at a time and keep those that leave the code alone.
- The last loop walks with the register of the .data base where the game keeps the loops' own: give that loop its own pointer.
- When only registers differ, try the orders of the declarations and of the first assignments by script: 1000 take 2 minutes.
- `beq .+8; b end` after `cmpwi`: a `switch` with one case. After a bool or float compare: `if (a || b) return;`; a nested
  `if` gives a plain `bne end` (Game/CraftCamera).
- A struct copied between two objects with r6 where ours has r4: both sides go through getters,
  `camera->GetNow()->mPlace = camera->GetView(0)->mPlace;`. `addi r9,r3,off; stwu 0x284(r9)`: `Vec3* to = &GetView(0)->mX; *to = *from;`.
- `lfs` of a member before the constant it is multiplied by: the member is a local first, `const f32 rate = p->mRate; k * rate`.
- A polynomial whose steps stay in one register: in-place statements (`v = t * v; v = 6.0f * v + b;`), not one expression; an
  argument the helper no longer needs is used again (`length = Chebyshev(..., length);`, `b = b - a;`): Engine/Spline.
- A value that several branches or loops of a function keep in turn has one register all through (`r24` everywhere): one
  variable declared at the top, not a `const` in each block (FalconFire's bone).
- `lwz r5,0(rL); lwz r5,n(r5)` (one register reused) before an index is scaled: a local pointer declared before the index
  is used, not the getter written out twice.
- Two saved registers swapped all through, one of them a parameter: work on a copy of it made in the first line,
  `Snowspeeder* craft = self;` (Game/Snowspeeder, Game/Slave: the Update functions).
- `mr r3,r4` before a call inside an inlined helper: a field of the object is passed beside it, `Pull(input, input->mAxis)`.
- A frame exactly one slot (4 or 8 bytes) off and nothing else: try each getter by itself by script. In a craft's Fire function,
  the first question is `InCockpit()` and the others `GetCraftCamera()->InCockpit()`; in SlaveWeaponsUpdate, one helper for
  the whole chain, `CockpitModel(craft)`, in place of `craft->GetCockpit()->mModel`.
- A gap of 0x44 or 0x48 below the other locals: a `Placement` whose code was removed (Game/CraftSteer).
- The order of the `FAbs` slots tells which call was written first, and each getter around one moves the slots after it.
- `state == x` tested on a value loaded once, while a set-state helper loads it again: the caller's read is a local,
  `const CraftState state = craft->mState;` (Game/CraftScene).
- A matrix made from angles: name the four products of the second and third columns in consts, in the order of their
  registers (`cxcz, sxsz, cxsz, sxcz`).
- `|=` and `&= ~` on a field with the frame 8 bytes short: the helper keeps the new value in a local before it stores it
  (Game/CraftSteer, AddRepeat).
- `1.0f` times another constant at run time, not folded: a plain (not const) local and a division, `f32 ahead = 1.0f; const f32
  step = ahead / 4;`. The same float register for the factors of two loops: one variable, assigned again before the second
  (Game/CraftGround).
- A call without a constant for its float argument, where f1 still holds the last call's result: that result is the
  argument (`length = Normalize(&way)`, then the ray).
- `fmuls f31,f1,f5` for a float scaled by a constant, whichever way the product is written: `turn *= 5.0f;` as a statement of
  its own after `f32 turn = FAbs(...)` (Game/CraftLevel).
- `bne .+8; b end` after a float compare with `cror`: the last part of one long condition, `if ((high && a <= 0) || (!high &&
  b >= 0)) return;`, not two `if`s.
- A frame tens of bytes off with `FAbs` slots in two blocks: count apart. Getters move all slots up from below; locals and
  float parameters that are not constants add above the slots of their block, so the distance between two blocks counts the
  setters called with a computed value in between (Game/CraftEdge, CraftKeepHeight: a script tried getters place by place).
- `fdivs f1,f1,f31` and the products in the next register, where a new local gets f5: the result goes into a variable that
  held something else before, `scale = LengthSq(axis); if (scale > 0) { ...; scale = sine / length;` (Engine/Math).
- 8 bytes too much in the frame with a pointer local to a float array: index from the first member, `(&q->x)[i]`.
- Two callee-saved floats swapped with the constants between them: declare the variable that is kept longest at the top of
  the loop's body, not in the block that sets it (GlowLightsUpdate).
- A field loaded twice for two arguments of one call, nothing between: one of them through an inline accessor, the other read
  directly, and the call among the arguments in a `const` local before (Game/Smoke, SmokeMakePuff).
- `v -= v * part` with v, the product and the difference in two registers: load first, then compute in place, `f32 v = p->v;
  f32 r = p->part; r = v * r; v -= r;` (Game/Smoke, SmokeStart).
- Only a struct on the stack is 4 bytes too low, or the frame 8 or 16 too small (or 0x40: a Placement,
  IonSparksUpdate): an unused local, `Color unused;`, after or before the used one. Both places are worth a try
  (Game/Smoke, Game/HitSparks, Game/Flares).
- `stw table; mr r3,rN; bl WObjectInit` and the hoisted table addresses in swapped registers: classes with virtual functions
  as in Game/Rocket, and `new` in a helper that keeps it in a local, `T* x = ...new NewT; return x;` (FlakSmokeMakeAll).
- `li r0,0; mulli r0,r0,12; add` for a constant index: a plain `int newest = 0;` as the index; a `const int` folds.
- A loop over an IndexList that keeps `next` with one `mr` instead of two: the whole loop is a helper that takes the address
  of the list's pointer, `ClearList(&g.mUsed)`.
- The saved registers of a loop over a list in the opposite order (item first instead of last): the whole loop, its counter and
  the item stand in an inline helper that the function only calls, `DrawAll();` (Game/ShotFlash, ShotFlashesDraw); or only
  the body does, `DrawItem(&items[i]);`.
- `addi r3,r1,off; fmr f1,fN` before a call, where `f(x, &out)` gives them the other way around: the pointer is the first
  parameter. Several callers with the same swap: the shared declaration is wrong (fn_7FC8E518 in Engine/Math.hpp).
- Two copies of `0.0f` and `1.0f` in saved float registers where ours has one: the same block written out twice in the
  function, not an inline helper called twice (Game/EngineGlow, FlameDraw).
- A constant one step under `0.0007843138f`: `0.2f / 255.0f`, folded; in a helper `RandomPart(most)` it is also loaded before
  what stands left of the call.
- `bool(p->flag)` and `p->flag != 0` give the same `neg/addic/subfe`, but other registers around it as an inline's argument.
- A frame 4 bytes too small and every local 4 too low: a parameter the function never uses, also `this` or a leftover one.
- `cmplwi; beq end; b cond` before a walk through a list: `if ((p = first) != nullptr) for (; p; p = p->next)`. Without the
  assignment in the `if` an extra `mr` appears.
- The frame's low area 4 bytes too small, all else the same: a parameter that nothing uses (ReticleDraw). An unused local, arrays
  too, takes its room as well (SightDraw).
- `mr r3,r6; clrlwi r4,r3,16; cmplwi` after an expanded call, r3 handed on as it is: `u32 n; if (u16(n = Take()) != kNone) Use(n);`
  with `u32` parameters that `Use` narrows itself (BoltFire).
- Two registers swapped in every copy of an expanded function: `u32 v; if ((v = a[i]) != x)` instead of `const u32 v` (BoltTake).
- `subi; clrlwi; cmplwi 2`: `u16(x - 8) <= 2`. `rlwinm` instead of `srawi` for a byte of a product: `u32(a * b) >> 8`.
- A very large switch whose cases are inline helpers (Game/Script, ScriptRun, 8,864 bytes). The compiler stops expanding at three
  levels and after a certain amount: `bl` to a helper of ours in one late case means that too many small ones were expanded
  before. Make casts and "next record" macros instead of inline functions, and put the switch into the function itself.
  The step to the next record decides which pointer lives on the stack: `(u32*)p + p->mSize + 2`, not `(u8*)p + (p->mSize * 4 + 8)`.
- `b end` followed by a second, unreachable `b end` in a switch: an empty-looking case that says `value = value; break;`.
- `rlwinm.` for the high half of a number that was a `u16`: `(number & 0xFF0000) >> 16`; `number >> 16 & 0xFF` folds to 0.
- `lwz rN; cmplwi rN` where ours tests r0 and copies it: declare in the condition, `if (T* const p = o->mP)`, or assign in it,
  `switch (type = ref >> 16 & 0xFF)`.
- `return a >= x && a <= y;` puts `li r3,0` in front of the comparisons; the same as `if ... return true; return false;` does not.
- Two bytes tested with `== 0` as arguments: load both into `u8` locals declared before the branches, then two `const bool`
  locals in the order of the `cntlzw` (ActHudTarget).
- `Mtx34* to; if (m != out) to = out; else to = &copy;` has 8 bytes less in the frame than `?:` (Engine/Math, fn_7FC9025C).
- A matrix set to the identity: the four zeros of the rotation in one chain of `=`, the translation's in a second.
- `addi rN,base,0x174; lwz 0x1c0(rN)` in a loop, while the same field is read as `0x334(base)` elsewhere: two globals of the
  file, one behind the other, not one struct (this compiler reaches all of a file's own bss from one base; Engine/HeightTerrain).
- A block that appears several times, once working directly on its result and then on a second variable, with a small frame:
  a macro, not an inline function (Engine/HeightTerrain, HeightShades).
- `add rX,index,byte; add rX,table,rX`: `byte + (index + table)`. Sums are put in a new order, and this one comes out so; a
  value written in two statements, `s = 2 * a; s += b; (c + s)`, keeps its order.
- A value read once more at the top although only a branch uses it: a `const` local before the `if`, `const s32 x = *column;`.
- An address like `&a[3]` set up twice, for a call and for a loop, where ours keeps it in a saved register: in the call as a
  number, `(T*)(s32(a) + 12)`, which the compiler doesn't share.
- Float registers of a value set before two nested loops: define it inside the outer loop; it is moved out, and its register
  changes. A factor used once (`z * z`) without a name of its own swaps two others (HeightLevelDraw: 5 words became 0).
- `lwz rN; cmpwi rN; blt` without a copy: `if ((n = p->mFirst) < 0) continue;`.
- `x[1]` stored before `x[0]`: a loop that counts down, unrolled, whose variable is used again later (Engine/TileTerrain).
- A frame 16 bytes too small where a global float is compared three times: read it through an inline getter.
- `frsqrte` and `fmuls` with no `frsp` between: `FRootEstimate(x)` of Vec.hpp. A decrement before the `bl`: `F(side--, ...)`.
- Clang: overflow of made-up numbers makes "WRONG" of code that is right: `"flags": ["-fwrapv"]`. Helpers of Vec.hpp called
  instead of expanded: `-finline-hint-functions`.

- One of the function's own locals that is set once and read once disappears into the expression but keeps its 4 bytes of the
  frame, in the order of the declarations (the first is the highest); a local read twice or set twice has none. So the gap
  between two known slots counts such names: `f32 less = (gap - x) / (10.0f + gap); speed -= less * ...` (FlockMoveMember, 89
  words became 9; FlockJoin, `const s32 to = i + n; list[to] = ...`). First try getters for the low part of the frame.
- `li r4,1; b; li r4,0; addi r29,r4,0; ... cmpwi r29`, ours compares r4 or has no copy: the `?:` gives another integer type than
  the variable, `const s32 first = s32(flip ? 1 : 0);` (Engine/MaterialStages, MaterialKind26).
- A frame 8 bytes too small and its locals 4 too low, with a struct filled by an inline setter: the setter works on a local pointer,
  `Vec3* const from = &eye; Set(from, x, y, z);`, while the calls after it get `&eye` (Engine/MaterialStages, fn_7FD3BD08).
- A u8 argument set after a float one is loaded (`lfs f1; li r3,1`) in every caller: the float stands first in the prototype (fn_7FD3C470).

## Inlining
- A function that exists and is also expanded elsewhere in its file, in normal order: a `static inline` helper with a thin
  wrapper, or, if many functions show it, `"mwcc": ["-inline", "auto"]` (System/Heap, System/VM; not a global setting).
- A helper with several statements is not inlined in a loop condition. A function containing `asm` is never auto-inlined.
- `li r3,size; bl MemNew; or. rN,r3,r3; beq; bl constructor`, and `mr r4,rN` before the next call's r3: `new T` with a declared
  constructor, not MemNew and an `if`.
- `&&`/`||` in a helper: `if (a || b) return true; return false;` gives one `li 1; b; li 0`; `return a || b;` a flag for each.
- Pointer and counter swapped in a loop that is the same in two functions: it was written out in both, not a helper.
- `mr` to the next register after an inlined call: the helper's return type and the variable differ in sign.
- With `-inline auto`, a helper with several statements inside another expanded helper stays `bl`. Where the game has it
  expanded at that depth, write its test out in the outer helper (Game/CraftGround, Distance).
- A recursive function expanded into itself and its callers a few levels deep, then called: `inline` and recursive. Helpers it
  calls that are expanded in the first level only are `inline` too, and stay `bl` in the deeper ones.
- `li 1; mr; mr` and three nested tests in different registers, then `mr r0`: `if (known) out = false; else out = Outside();`
  with `return a || b || c || d;` in the helper; `?:` drops the last copy.
- A call that is expanded in small callers but stays `bl` inside a function that is itself expanded: two levels deep is the
  limit, so the `bl`s show how the source nests. If every function of the file is also there by itself, the file is
  `"mwcc": ["-inline", "auto"]` with no `inline` in it, not `inline` functions (an implicit destructor's body and a third-level
  `bl` only come right that way). One function that stays a call: `#pragma auto_inline off`/`on` around it.
  Clang then needs `-fno-inline-functions`, or check.py reports calls that ours lacks.
- With `-inline auto` a named local more can be what keeps a function from being expanded in its callers: read the global twice,
  or assign in the condition (BoltTake).
- Counter in r31 and pointer in r30 in a loop over an array, when r30 and r31 come out: the loop alone in a small inline helper;
  several in a row, one helper each (BoltsLoad, BoltsDrop).
- `new X` with other registers and 4 or 8 bytes of frame: a one-line inline that returns `new X` in its own type, a second pointer
  of the real type for the calls, and the first one cast again in the `return` (MuzzleFlash).
- An assembly function of the original written as C++ gets expanded by `-inline auto`: `#pragma auto_inline off`/`on` around it,
  and `[[clang::noinline]]` for clang (BoltPasses).

## Vector code
Inline functions of `include/Engine/Vec.hpp`; the result comes first and may be an argument too. Their f0-f5 are fixed, so
the other floats of such a function start above them, and a function without them starts at f0. Arguments are set up from
the last to the first: a constant, the pointers of b and a, then the result's.
- `psq_l f0(a); psq_l f2(b); lfs f1; lfs f3`, then `ps_sub; fsubs`: `VecSub(out, a, b)`; `ps_add; fadds`: `VecAdd`; `ps_mul;
  fmuls`: `VecMul`. With `psq_l f4; lfs f5` and `ps_madd; fmadds`: `VecAddMul`.
- `psq_l f0; lfs f1; ps_neg; fneg`: `VecNeg`. `psq_l f0; lfs f2; ps_muls0; fmuls`: `VecScale(out, v, scale)`.
- `psq_l f0(v); psq_l f3(dir); ps_madds0 f0,f3,s,f0; fmadds f2,f4,s,f2`: `VecAddScaled(out, v, dir, s)`. With a `ps_neg` of
  the factor after both `psq_l`: `VecSubScaled`.
- `psq_l f3(b); lfs f4; psq_l f0(a); ps_muls0 f3; ps_madds0 f0,f0,s,f3`: `VecScaledSum(out, a, b, s)`. With a `ps_neg` of the
  factor before it: `VecScaledDiff`.
- `psq_l f0; psq_l f3; ps_mul f0; fmadd f2; ps_sum0`: `VecDot(a, b)`. `psq_l f2; lfs f3; ps_mul f4; fmadds f5; ps_sum0`:
  `VecLengthSq(v)`. An `lfs` missing or turned into `fmr` is the compiler's work: the value was in a register already.
- `subf r0,r0,r0` and three `stw`: `VecZero(out)`.
- `fsubs f0,x,low; fsubs f4,high,x; fsel; fsel`: `FClamp(x, low, high)`. `fsubs f0,b,a; fsel r,f0,a,b`: `FMin(a, b)`;
  `fsubs f0,a,b; fsel r,f0,a,b`: `FMax(a, b)`.
- `stfs; lwz; clrlwi r0,r0,1; stw; lfs`: `FAbs(x)`.
- Vectors inside a struct must be real `Vec3` members (`&place->mAxis.z`), not casts into a float array. CodeWarrior 1.2.5
  takes anonymous unions, not anonymous structs.
- Assembly of the original may set a quantizer (`mtspr 919`): SetTextureQuantizer in Vec.hpp. The test runs leave it 0, so `psq_st`
  with it writes two floats there.

## The rest
- "rounding" from check.py can hide a wrong constant: compare its bits with the game's (pi / 180 is 0x3C8EFA35,
  `0.017453292f`; `0.01745329f` is one less).
- `fmuls f0,x,c`: `x / 2.0f`, `x / 4.0f`; the constant first: `x * 0.5f`. `fcmpu f(value),f0`: `if (value)`; swapped:
  `value != 0.0f`.
- A constant one digit off a round number times 1.3: `f32(x * 1.3)`, in double. One digit off that: the sum of two such
  numbers through an inline helper, which also takes stack slots.
- `fadds` of 0.0f inside a formula: `Lerp(0.0f, b, t)` inlined, `a + t * (b - a)`.
- `lwz r12,T(r3); lwz r12,n(r12)`: a virtual call. Declare the table as GUIDE.md says.
- Redundant `b` to the next instruction and unmerged `mr`/`cmplwi`: no peephole pass, `"mwcc": ["-opt", "nopeephole"]`
  (seen after an asm function in the same file). When only the functions after it look so: `#pragma peephole off` there.
- check.py leaves the variables that a file defines at zero. For tables of objects run it on a copy that declares them
  `extern` (`RS2_SRC`, `RS2_OBJ`), with a builder in tools/shapes.py.
- `__fabs(x)` is the compiler's own; clearing the sign bit in memory is something else.
- A folded constant whose last digit is off a round number: a two-level helper, `Times(x, factor)` in `Quick(x)`;
  one like 37.24226 (0x4214F812) is `ToDegrees(0.65f)`, folded after inlining.
- A MakeCockpit function 8 bytes short in the frame and else the same: `new XCockpit` stands in a small inline function of
  its own that returns it (Game/FalconGun).
- `x / 2.0f` of two sums whose multiplications are interleaved: `side /= 2.0f; up /= 2.0f;` after both sums, and which of
  them has its `1 - m` in a const of its own decides the registers. Drawing such orders by random took 5 minutes
  (FalconGunCockpitAim).
- Addresses of an object's parts kept in saved registers across an inlined function: small `Get` methods at the call,
  `CockpitAnglesOf(p->mTurn.GetValue(), &p->GetAngles()->x, &p->GetAngles()->y)` (CockpitTurnHead). A sum of two products with
  the operands of `fadds` swapped: name each product in a const of its own first.
- A call that has a value in f1 already looks right without that argument: a declaration that lacks it still matches, but
  clang's build then passes nothing (`LasersTrigger` in the units of the craft). Compare it with the definition.
- Same instructions, but other registers for whole objects, or `mr`/`addi r,r,0` and the loads of two arguments swapped: read
  the fields through small getters that return the value (`spring->GetA()`, `GetStiffness()`; a vector: `const Vec3* GetAxis()`)
  everywhere in the function. A getter that returns `const T&` gives other code than one that returns `T`: try both.
- An argument loaded into a saved `f31` before the call that `out[f(a, b)] += x` makes: a helper `Add(m, row, column, value)`
  over `f32& At(m, row, column)`.
- Every local and every parameter of an inlined function that isn't a plain name takes its 4 bytes of the frame, also when it
  only lives in a register. A frame too small by n words lacks that many; one of the function's own locals takes none.
- `row * columns - 1` kept over a loop while the column is added inside: write `column + row * columns - 1`, without brackets.
- `lfs f(i)` of a member before a virtual call whose result it is added to: `GetPos()->x - GetRadius()`, not `- mRadius`.
- Two `return true` at the end where one would do: `if (a) { ...; return true; } return true;`.
- `const` on a local pointer into a list can change the frame; try without it.
- `new X` in a unit of the check: `void* operator new(unsigned long size) { return MemNew(size); }` for clang only, with
  `-fcheck-new` and `"expanded": ["operator new"]` in the unit's .json: the game's looks for null.
- A constant one step off a round number (0x3EB33334, not 0.35f): a difference folded by the compiler, `1.0f - 0.65f`. In
  `match.py --diff` the `.` before a line whose text is the same means that the data behind it differs. check.py grades such
  a constant `rounding`, so look at every one of those.
- Two loads swapped in registers (r4 for r5) in a one-line quotient: put the read of the first field in a small inline
  function, and give the divisor its const first (SkyhopperIonCharge).
- r3 where the game has r0 for a value read from a table and stored: the value is an `s32`, not a `u16` (HudSpriteInit).
- `lis; addi rN` once and `off(rN)` for several constant tables: they are `const` tables of this file, each used by its own name;
  the compiler pools them. A struct or an `extern` for all of them leaves 2 words (Game/MissileLock, TargetDraw).
- Something the game works out before a loop (`(alpha * 110) >> 8`) and we have in the wrong place or register: write it inside
  the loop, the compiler moves it out by itself.
- check.py says WRONG where match.py shows only registers: look for a call of memcpy in ours (clang copies a Placement that way).
  It shifts the numbers of the calls, and with them the made-up results. `"-mllvm", "-max-store-memcpy=32"` in the unit's flags.
- The order in which a call's arguments are loaded shows how float and integer parameters are mixed in the declaration
  (`f(const Vec3* angles, f32 x, f32 y, u32 look)`), although the registers alone don't.
- An inlined helper's own locals lie in the frame in reverse: its last one is the highest, a function's own first one is.
- One saved float register for a row of unrelated values: a single variable, `value = Depth(...); ... value = 1.0f - edge;`.
- `addi r0,rN,lo; mr r3,r0` in both arms of a choice between two strings before a call: `const char* name; switch (...)` in the
  function itself, not a helper that returns it; where that function is expanded elsewhere the copies are gone (Game/VolFog).
- A class with a base at +0x1C that has a table, and a second table further on: `struct New : First, Second, Part` with a
  `virtual` of its own. The part's constructor runs before the tables are stored only if it is a base, not a member (VolFogNew).
- `or. r4,rN,rN; beq; addi r4,r4,0x1c`: a pointer turned into one to its second base. Without the test: a method of that base.
- `rlwinm` of a comparison, `addi rN,r3,0`, then `clrlwi` at each use: a `u8` that gets the result of a `bool` helper.
- A large sum of products: writing the squares out (`(r.x * r.x)`) and the first statement first fixed all
  16 float registers at once, where named squares left 150 words (VolFogSetUpDraw).
- clang returns the argument itself when it knows that the callee does, and check.py calls that a wrong pointer:
  `"-mllvm", "-opt-disable=function-attrs"`.
- `"mwcc": ["-inline", "auto,level=3"]`: the game expands three levels of calls and calls the fourth, as in chains of
  constructors where the base's stays a `bl`. `auto` alone expands all of them, `level=2` too few (Game/Rocket, Game/Bomb).
- Several tables stored by such a chain: classes derived from a front of 0x80 bytes with `virtual ~X();`, declared for the
  game's compiler only, and a plain `mTable` with its stores for clang. Name the tables `X::__vt` (include/Game/NewObject.hpp).
- Expanded destructors with several `stw table,0x80(rN)`: each level stores through a pointer of another type, the innermost
  through a member; with the same type everywhere the compiler merges the addresses (Game/Rocket, SetTable).
- What `new` returns in the wrong register (r31 for r25): keep the pointer in the type of the `new` and cast it where it is used,
  not in the initializer. The other way round for a parameter: a one-line inline cast helper costs a copy (`mr` for
  `addi rN,rM,0`) where a reinterpret_cast written out does not (BombDrop, BombInit).
- Registers of a loop over an array all shifted by one: put the loop alone in a small inline function (BombsLoad,
  EffectsClear, FreeSprites). Conversely the wrong vector in the first register: a one-line inline for the first operation
  of the row only (BombTrace, Step).
- `x += dt; if (x > limit)` reloads x; `if ((x += dt) > limit)` keeps it in its register.
- `const bool ok = F(); if (!ok) return false;` has a frame 8 bytes larger than `if (!F()) return false;`.
- Two branches to the end of a `switch` before its only body: two empty cases stand before it (EffectsUpdateLights).
- `or. r3,r0,r0` after a search that was expanded: `if ((p = Find(i)) != nullptr)` with `p` declared at the top of the
  function; use another variable in the second loop, or that one gets `cmplwi` (EffectObjectsAttach).
- Color or flag bytes stored backwards (b, g, r): one chain, `c->r = c->g = c->b = x;`.
- Room in the frame below a buffer that nothing uses: a struct whose fields all went to registers (ModelFiles in
  EffectModelLoad).
- `[[gnu::flatten]]` on a function, for clang only, where the game expands functions of the same file that it also calls
  elsewhere (ObjectBlowUp). `[[gnu::weak]]` on one that always returns the same value keeps clang from dropping the callers'
  tests (RocketInit).
- A constant passed by its address and WRONG as `data:...` in check.py: `extern const X k; const X k = ...;` and its name in
  config/names (kCraftOnly in Game/Bomb).
- Two calls of Random as arguments: the game's compiler works out the last one first, clang the first. Give one a local.
- The saved float registers of constants that a loop keeps are in another order (all else equal): `low + range / 255.0f *
  s32(Random() & 0xFF)` written out in each place, as a macro, not as an inline function (Game/Harvey).
- `lfs` of a constant between `lwz` of an argument and the call, while the other order would be natural: the called function's
  parameters have another order than declared. A scratch copy with a renamed prototype shows it (BoltShow, CameraSeesPoint).
  Where the floats stand among the others can't be seen in the function itself, only in the order its callers load them: the
  last argument first. Whole families were wrong that way (MissileFire, BombDrop, ChunkAdd). After such a change try the
  other forms of the arguments again: getters that were right with the wrong order may not be any more.
- `--diff`: a line with `.` has the same text but other data behind it. With the same registers all around it, compare the
  constant itself: in ObjectBlowUp it was 0.3 for the game's 0.4, and the test runs hadn't seen it.
- The last store of a function that fills `*out` comes too late: it returns `out` (ColorBlend, ColorBlendList).
- `x &= ~n` and `x = x & ~n` are scheduled differently (EffectModelLoad).
- A loop with a constant count that counts down with one `li` in another place: `long i` (WaterEffectsClose).
- The address of a matrix computed before a float is tested: declare the matrix before the local that gets the float
  (WaterEffectsDraw).
- `lfs` of a product's factor before the constant, the frame right: a getter with the whole product (`0.8f * p->mSpeed`).
- The start of a loop's pointer computed with `mulli` from a counter that is 0: the body calls an inline function with
  `&array[i]`, and that one has the inner loop in another inline function (Game/FlareLists, 7FC7FECC).
- `mr. r3,rN` and later `clrlwi.` of a second flag: `u8 any; if ((any = a) || (any = b))`.
- Saved float registers follow the order of declaration, high to low: declare all that a loop carries before it, in that
  order. Addresses of locals taken before a loop in another order: pointer locals set in that order.
- Four vertices of a strip unrolled, z, y, x loaded first: a loop with a constant count over arrays (Game/Trail).
- A bool that goes through `neg; addic; subfe; clrlwi`: a `u8` local set from an inline getter with a `bool` local.
- check.py: a method of a derived struct declared with the base's pointer gets only the base's few bytes, so its fields
  overlap other objects and runs differ. Declare it with the derived type.
- Globals that a file defines itself: 3 or more references in one function go through the first one's address (`lis; addi
  base; off(base)`), 1 or 2 address each object alone. An `extern` or one merged struct gives neither, so a table used by
  two of our files with this pattern means that they were one file (Game/RayCast.cpp was two; joining them matched 9 more).
  The same goes for a `static inline` helper that two neighboring files repeat.
- `add rP,r0,rP` and `slwi r3; lbz r0; mullw` where a pointer steps over data of variable size: name the size of one entry
  and the sum of bytes, `const int size = stride * 2; const u32 bytes = size * p->mCount; p = (T*)(bytes + u32(p));`
  (Game/RayCast, RayPolygons).
- `cmpwi; beq end` for a value that does nothing, in the middle of a switch's tests: one `case 0: break;` before the others.
  Each more empty case adds or removes a test.
- A float parameter copied to a second saved register at the start of every turn of a loop: `const f32 size = radius;` as
  the first line of the loop's body (SphereRayModel).
- Frame 4 or 8 bytes too small with all else equal: the original had locals that nothing used, or the unused result of a
  call. Don't write such filler (GUIDE.md): the function stays `equivalent` (RaysAddObject, RaysMoveObject, RayModel,
  HeightLevelDraw, HeightLevelShades, HeightSphereRayBlocks, DecorationTreeDraw, fn_7FC96968).
- 84 words of registers only, one hoisted address in another register: a value may be read through another object that holds a
  copy of it, `Rocks()[k].mKind` for `Rocks()[number].mKind` (RockFieldHit). Such a mistake is real where the two differ.
- The function's own copy of a constant address (`&g.points[0]`) and another pointer in swapped registers: swap their two
  declarations; the last one computed is not always the last one declared (SphereRayModel).
- check.py: WRONG in a function that is right, because a made-up byte in a `bool` is neither 0 nor 1: the game's compiler tests it
  for nonzero, clang its lowest bit. Give the objects a builder in shapes.py that writes 0 or 1 (DecorationTree).
- check.py with polygons, trees of shapes or null points: `"opt": "-Og"` with `-fno-delete-null-pointer-checks` and
  `-finline-hint-functions` keeps clang from dropping reads the game does before it returns.
- `li r0,0/1` tests that end in plain `or; clrlwi.` instead of a second `neg; addic; subfe`: the result is collected in a `u8`,
  `u8 has = A(); has |= B(); return has;` in a `u8` function. `bool |=` and `a | b` in a bool function normalize again, and a
  chain `has = has && C();` gives `clrlwi. r0; li rN,0; beq; ...; li rN,1` (Game/Hangar).
- Frame larger by many words in a function full of small tests: name what the test reads in the inline helper (`const T* p =
  &table[i]; return p->x >= y;`), 4 bytes for each place it is used; dead `const f32 left = 255.0f - x;` lines count too.
- A value loaded again although the loop's condition has just loaded it (`lwz r0,0(rN)` twice, `clrlwi` last): a volatile read.
- A short array without a size (`s32 a[] = {1, -1};`) goes to .data, with its size (`s32 a[2]`) to .sdata.
- `clrlwi rN,r3,24` once, straight into a saved register, and no further one when it is used: `int x = F() & 0xFF;`, not a
  `u8` variable and not `u8(F())` (HangarLoad).
- A macro for an inline function whose float or loop variables come out in other registers: `(a) <= (b) ? (a) : (b)` costs no
  frame, while each inline float parameter takes 4 bytes; a `switch` on a variable written in place keeps its register
  (Game/TerrainRay, the mission rules of Game/Hangar).
- Saved registers of a loop in another order, all else equal: pass the loop's values to a two-line inline helper as its
  arguments, `Start(list[i], table[i].id, &places[i])` (HangarSoundsStart), or declare the counter before or after it.
- A float turned into an integer that is then clamped (`lwz rN; cmpwi rN,0`, ours stores the double twice): the variable is
  `long`, not `int` (Game/Decorations, the level of detail).
- `extsh rN,rN` on an index in the register before the base is loaded into `r0`: `s32 number = s16(a + b * 5 + c * 25);`, not
  `const` and not an `s16` variable. Members of a struct on the stack, read again after a store: work the number out in place, a
  helper that takes the struct's address prevents the sharing (Game/AsteroidsMove).
- A float constant that divides last ranks too high: split the statement, `f32 part = 255.0f * (d + 600.0f); part /= 200.0f;`.
- The largest of three `FAbs`, frame a few words too big: `f32 most = FAbs(x); f32 other = FAbs(y); if (other > most) most =
  other; other = FAbs(z); ...`, one variable for the second and the third.
- `clrlwi r0; b; clrlwi r0; cmpwi r0,0` after one of two calls: `s32 near; if (c) near = A(); else near = B(); if (near)`.
- `xori rN,rN,0xffff; xoris rN,rN,0xffff` where ours has `nor`: `x ^ 0xFFFFFFFF`, not `~x`. `srwi/addze` for a half of signed
  numbers is `/ 2`, a plain `srawi` is `>> 1`.
- The array's base loaded before a call whose result goes into an element, and used again for the call's argument: an accessor
  of the array on both sides, `Items()[n].length = Length(&Items()[n].speed)`; with `list->items[n]` it is loaded after it.
- `cmpwi` on a global byte compared with the variable set to 0 just before: `kind = 0; ... if (kind == field->mKind)`; with a
  literal 0 it is `cmplwi`.
- A float limit in `f7` and the value it limits in `f6`, the game the other way round: two statements for the limit,
  `f32 most = list[i].rate; most = dt * most;` (Game/RockField).
- A call with an argument whose value differs only by a `fmr`/`mr` from ours: compare what it does with it, it may be another value
  (seconds for frames in Engine/AnimHandler). Clang and check.py say "ours lacks the call" for it.
- `fdivs f1,f1,fN` with a call's result, ours `fdivs f5,f1,fN`: one variable for the argument and the result, `f32 back = a - b;
  back = Sqrt(back) / speed;` (HeightSphereRayEdges).
- `fmr f30,f29; ... fcmpo f30`, ours compares `f29`: the copy is made in the condition, `if ((left = length) <= 0.0f)`. In the
  same way `if ((hit.mShape = found.mShape) == kAround)` for a copied field that is then tested in `r0` (StaticModelRay).
- A copy of a clamped value (`cmpw; bgt; mr`) that ours leaves out, frame too big by a few words: `int` and `long` mixed, `long`
  locals or a `0L` in the clamp macro, keep the copies apart (HeightAt in Game/HeightRay).
- A field loaded again on one side of a second `?:` although its value is still in a register: that side reads it as an `int`, the
  field and the test are `s32` (Game/TowCable, TowCableIsGoingRound).
- A frame 4 or 8 bytes too big in functions with `dynamic_cast` (fn_8004DDF8): a macro for the call, not an inline helper (TowCable).
- `bne .+0xc; b end; b end`: `if (f()) { if (x != -1) { /* nothing */ } else { return; } } else { return; }` (TowCableGetAngles).
- Copies of a Vec3 or a Placement with the loads around them in swapped registers: `camera->GetView(0)->mPlace`, not
  `camera->mViews[0].mPlace` (TowCableTrip, TowCableStartView).
- A load that ours moves down to its only use: the variable, or one that it is computed from, is assigned again in between.
- Two .bss tables from one base set up at the function's start, one of them walked with that same register: both are defined in
  this file and indexed, `gTable[i]`, not walked by a pointer (HeightSphereRayBlocks).
- `cmpwi 4; beq; bge; cmpwi 1; beq; bge` around cases 2, 3, 5 and 6: cases 1 and 4 stand there too, with only a `break`.
- `fmuls f27,f28,f0` for a product with 0.125, ours `f0,f28`: a division, `size / 8.0f`.
- x, y and z loaded or computed first and stored after that: an inline helper `Set(&v, x, y, z)` (HeightSphereRay).
- A parameter whose address is taken sits in its caller's argument area: 8(r1) plus 4 for each parameter before it, floats
  included. Its offset tells its place in the declaration (RocksTrace: length at 0x10 is the third).
- `mulli; add` with the array pointer reloaded each time, but the registers of hoisted addresses and constants all in another
  order: `static inline T* Rocks() { return gRocks->mRocks; }` and `Rocks()[i].x` everywhere (159 words to 10 in RockFieldDraw).
- `addi rN,r1,off` of locals hoisted from an inline test, in each other's registers: pointer locals in the inline function. The
  order they are declared in gives the registers, the place where they are assigned the order of the `addi`:
  `const Vec3* own; const Vec3* to = pos; ... own = cameraSpeed;` (RocksDraw).
- `mullw r4; mulli rA,r4; mr rN,r4`, ours `addi rN,r4,0; mulli rA,rN`: the loop's variable starts from a separate
  `const s32 first = cell * size;` (AsteroidsLoad).
- A Vec3's worth of frame missing, float constants in each other's registers: the rounded values went into a local Vec3 first,
  and `at.x = middle.x - k;` stands in front of each loop.
- A local 4 bytes too high below the saved registers, all else equal: give an inline getter's result its own variable before the
  cast, `const LevelObject* object = ObjectOfRef(n); const Kind* from = reinterpret_cast<const Kind*>(object);`.
- `lwz 0(rA)` and `lwz 0(rB)` with two pointers stepping through one array: the index has two types, `list[k]` and `list[u32(k)]`
  (nearly: RockNodeAdd still differs).
- `li rN,0; slwi r0,rN,1` for the first index of a search for the smallest: written out in the function, `s32 best = 0; for (s32 i =
  1; ...)`, not in an inline helper (AiSeekerInit, AiGunInit).
- `lhzu r0,off(r3); rlwinm; sth r0,0(r3)` for a cleared bit of a `u16` field: `p->mFlags = p->mFlags & ~kBit`, not `&=`
  (AiMovingUpdateDodge).
- `extsh r0,r5; sth r0` for a parameter that ends in an `s16` field: the parameter is an `s32`, stored as `s16(bone)`.
- A call that seems to lack a float argument while a constant used as a factor just before is still in that register: the constant is
  the argument (fn_7FC7C910 in AiMovingDamage).
- `li rI,0; slwi r0,rI,2; add rP,base,r0; ...; li rN,0; b cond` before a loop that counts something else on the side: two `s32`, chained,
  `s32 i, number; for (i = number = 0; i < 5; i++)` (fn_7FCDB0E0).
- An `addi rP,table,n` too many in an inlined helper with a constant index: write `gTable[item].mField` every time, no pointer to the
  entry (ShowText in the pause menu; it also serves the callers with a variable index).
- Colors set with a `fmuls; fctiwz` between their loads: a helper that takes the color by reference and the alpha as a `u8`, and the
  drawing call after it in the caller (fn_7FCDB598).
- Unrolled loop, `addi rT,rI,-1` steps in a copy and `mr rI,rT` at its end, one branch of the loop for each direction:
  `at = backwards ? at - 1 : at + 1;` in a single loop, split by the compiler; not `at--` in two written loops (fn_7FCCCDF0).
- `cmpwi rN,21; li r0,21; b; mr r0,rN; mr rN,r0`, the clamped value copied both ways: `n = n > 21 ? 21L : n;`, a `long` constant
  and the same variable on both sides (fn_7FCCD32C).
- A clamp to `dt` that first copies it (`fmr f1,f30`): a local, `const f32 most = dt; Between(x, -most, most)`; the copies of the
  result (`b; fmr f1,x; fmr x,f1`): the helper has `if (x > high) return high; return x;`, not `?:` (fn_7FCCD32C).
- Sums clamped in a register other than the loaded byte's: one variable for all of them, declared outside the loop,
  `sum = a[i] + k; a[i] = sum > 255 ? 255 : sum;`. Loop products stepped before the index: the index is stepped in the `for`
  header after the counter, `--k, at = (at + 1) % 255` (fn_7FCCC940).
- An `lwz` argument scheduled after the int-to-float conversions of the others: that parameter is the last in the declaration.
- An array filled in a small loop, `addi` for its addresses after the loads of the loop's constants and 4 bytes less in the frame:
  one counter declared at the top serves two loops, `int i; ... for (i = 0; ...) ... for (i = 0; ...)`, the second one fully
  unrolled (four vertices whose texture coordinates are all loaded first; TargetingPicture).
- Ints turned to floats into stack slots that nothing reads, between volatile stores: values worked out and never used in an inline
  helper, `const f32 x = (corner.x - left) / width;`; the compiler drops all but the `stw` pairs. The place of the lines between
  the stores decides their order (TargetingDraw).
- `*to++ = v` and `to[i] = v` differ in an unrolled fill only by 8 bytes of frame and two registers swapped (TargetingOpen).
- `lwz r4,lo(sym)(r3)` against `addi r3; lwz 0(r3)` for the argument of an inline asm helper: read the pointer through a getter,
  `&gCraftManager.GetCraft()->mPlace.mPos` (TargetingLookAtBomb).
- A value taken from two constants in r0, then `mr rN,r0`: the variable is of an enum type (`VolumeKind which` in fn_7FCD9888).
- `li rN,3 ... cmpw rN,r0` with the constant in a saved register: `int mode = 3;` (not const) compared with a getter that returns a
  `long`; int and long mixed keep the constant from being put into the comparison (WingmenAttack).
- Float constants loaded once in front of an if/else whose branches both store them: locals declared without a value and assigned
  later, `f32 ahead; ... ahead = 52.0f;`; const or initialized ones are put back into the branches (Wingmen).
- `lwz r12` alone in front of `mr r3` and the float argument of a virtual call: the object is cast into a const local pointer first,
  `Face* const face = ...; face->Turning(turn);`.
- Epilogue with `mtlr` before `addi r1` after several stores into an array: the array goes through a local pointer, `ObjectId* const
  ids = w->mIds;` (WingmenInit).
- Large locals (a matrix, vectors) 4 to 12 bytes off with the same frame size: declare them at the top of the function, the one with the
  highest address first; a field read inside a nested call's argument goes into a small getter (AiMoverEvent).
- An array one word too high in the frame, all else equal: a const local that takes an inline helper's result is declared without a
  value and assigned inside the test, `s32 n; if ((n = Number(x)) != 0)` (AiMoverNextPath).
- The game keeps a masked value (`clrlwi. r6,r5,16`) and uses it again for a second inlined test: pass the field itself to the inline
  helper both times, not a local copy of it (AiMoverNextPath).
- `stw r6,off(r30)` between the comparison of r6 and its branch: `if ((obj->mField = F()))`; as two statements it is read back.
- An inline getter's struct argument: `Next(mover, change)` that reads `change->mUntil` inside keeps the registers, passing the field
  doesn't (AiMoverEvent).
- A test that uses the register of the copy, one word off, all else equal (`fcmpo f3,f4` for `f2`): declare both without a value and
  chain them, the original first, `f32 way, turn; turn = way = a - b;`, then test `way` first (AiAvoidDepth).
- Slots missing in the frame's low area: list the words missing below the first `FAbs` slot, between each two locals and above the
  last one, then measure what each small change adds to each place before combining them (AiHoverUpdate). A getter given
  `move->mObject` adds to the low area; `Rate(Difference(a, b))` adds low, a local in the rate's helper adds above it.
- One word missing between two locals with an address: a non-const local between them that starts from a constant and is used later
  (`s32 kind = kCraftSnowspeeder;`). A const one or one without a value adds nothing (AiHoverUpdate).
- `x = way; if (x > most) x = most; else if (x < -most) x = -most;` gives "compare the first, fmr, compare the copy". A clamp or
  a length that must get a lower saved register than a parameter: work it out in an inline function that returns it (AiGenericMoveFall).
- `x = 0` written as `li r5,0; addi r6,r5,0` and the loop's offset next to its counter: the loop is an inline helper of its own with
  `s32 i;` declared before the other locals (HeightShadowsLoad).
- A wrapped sum `(size << 16) + by + at` that is off by the order of its operands or by 8 bytes of frame: an inline helper with
  `const s32& size` as one of its parameters (HeightSquaresMove).
- A loop's head jumped to from the end of the function (`lfs f1,global; b loop` after everything else): the condition reads the global
  itself, `while (gSunTime >= key[1].mTime)`, not a local copy (fn_7FCC9158).
- Frame 8 or 16 bytes too small and nothing else wrong in arithmetic on converted bytes: the mix is an inline helper that takes the
  bytes as `s32`; another one that takes them as `const u8&` adds nothing (fn_7FCC9158, fn_7FCC9324).
- `u8` result of a float without `clrlwi`: `return u8(expression)`, not `s32(expression)` (fn_7FCC9324).
- A `true`/`false` or `1`/`0` that goes to a `u8` parameter without `clrlwi`: `x ? true : false` (fn_7FCC9840).
- `a / 8 + b + 0x20` whose constant is added first: `size = a / 8; size = u32(size) + b;` and the constant in a statement of its own or
  inside the call, `HeapAlloc(size += 0x20, 0)`; the signed and unsigned mix keeps the order (fn_7FCC9BE8, fn_7FCC9D5C).
- One base register for data that another .cpp defines, `lfs 0xa68(r10)`: an extern struct over the whole of that data and a local
  pointer to it, set before the first test (Game/Picture).
- Long float expressions with only the registers wrong: which subexpressions are locals decides, and the order of declaration of
  those; try combinations by a program (SunFind: only z and x*x are locals, declared cosine, xx, sine, degrees, z).
- A gap of 12 bytes in the frame between two locals with an address, floats `u` and `v` in registers: they are `x` and `z` of a
  `Vec3` that never reaches memory (RadarDrawMap).
- The game steps one pointer for each array of a struct where ours adds the index to one base: write the pointers out, set before
  the loop and stepped in its head, and declare them with all other locals at the top in the order of the registers (RadarFindDots).
- A static table in a function that is filled behind a guard: the place of `static T table[n];` is where the guard byte is tested
  (RadarDrawArrow).
- `mr` of a clamped integer into the byte that is stored: `const long v = long(x) + 8; const long high = v < 0 ? 0 : v > 255 ? 255 :
  v;`, all of it `long` (RadarMakeHeightMap).
- `a->Get() / b->Get()` calls the right one first here, clang the left one, and check.py then says WRONG for code that is only
  registers off. Read the first one into a local; it may cost words (OrdersUpdate).
- Where a struct lies in the frame: a number that is set in branches (`first = AT_LEAST(f(x), 0);`) has a slot, and the slots go
  down in the order of the declarations. `s32 firstX, lastX; Vec3 at, size;` puts both numbers above the vectors. Frame 8 short:
  name the working values as well (`high`, `word`) and declare them with the others at the top (fn_7FCC13E4, fn_7FCC1C6C).
- An index with a constant part kept in a register over the inner loops: `const s32 first = near << 7;` and `table[first | n]`
  (HeightTerrainTiles).
- An `?:` evaluated again and again with the same operands: it stands in the arguments of nested inline functions, which put the
  expression in wherever they use the parameter without a local in between (WaterCornerNear).
- Test data for paired-single code: set `quantizers` in the .json to what the caller sets, and align tables whose index is put into
  the address with `rlwimi`.
- A file whose functions are only off by the base of their data (`lis/addi` per object against one shared base) may be half of an
  original file: append the other half before trying anything else. PauseMenu and what was PauseObjectives gained 3 matches.
- `mfcr r0; rlwinm. r0,r0,2,31,31; beq` after a float compare: a named result, `const bool stunned = x > 0.0f; if (stunned)`
  (Game/Turret).
- A long sum of products kept in one saved float register: a statement for each, `v = a; v += b; v -= c;` (Game/Turret, PlanesMeet).
- `lfs f3; ...; fsel f3,f0,f1,f3` where ours keeps the sum in f3 and the limit in f5: the sum in a variable that the minimum goes
  back into, `how = a + b; how = FMin(how, 3.0f);` (ObjTieFallSound).
- A pair copied word by word and a frame 8 bytes bigger: a getter for each, `to.mObject = TargetObject(gun); to.mPoint =
  TargetPoint(gun);`; the struct assignment loads both first (ObjTieBomberFire).
- `li r3,0; b end` between the compares and the cases of a switch: `default: return false;` stands first (ObjTieBreakWings).
- An inline helper's locals lie the other way round than a function's: the one declared first is lowest (ObjTie, BlowUp).
- Third-level inlines stay calls: a helper of two helpers that call VecSub has to be one flat helper (ObjTie, BlowUp).
- Two numbers got by the same inline helper, one after the other, and a frame 8 bytes too big: one `s32 number` for both (AtptWaitIsOver).
- A frame 8 bytes short before a call with bones: the row of the table chosen in an inline helper, `Bone(kBones[p->mSet], p)`; and
  `li r0,N; mr r6,r0`: `const s32 bone = BoneOf(p);` where the helper returns a `?:` (ObjShuttle, ObjXWing).
- `mr r4,r0` between two virtual calls, the first one's result an argument of the second: keep it in a `const s32`, no nested calls (AtptAim).
- A global's address in a saved register from the function's start, its only use after a call: the body is a loop of one turn,
  `for (int i = 0; i < kShotsAtOnce; i++)`, which leaves nothing but what it moved out. A ship's Fire function (ObjAWing, ObjYWing).
- `if (f(x)) goto on; b end` (`bne .+8; b end`) after a null check that ends the function too: one condition, `if (!p->mX ||
  !f(p->mX)) return;`. Two `if`s give `beq end` (ObjDs2FireDrawMovie).
- `stfs f1,a; stfs f0,b` where `b = c / a` was worked out before `a` was stored: `b = c / (a = x);` (ObjCutsceneShieldInit).
- `addi rP,rCloth,4; lwz 0x18(rP); add` for a list inside a part: a helper that takes the part and returns a reference,
  `Vec3& PosOf(ParticleSystem* s, u32 i)` (ObjBalloonCloth).
- `lwz rP` before the `lfs` of a constant in a store: an inline setter, `SetNumber(&p->mField, 0.5f)` (ObjBalloonCloth).
- `rP+0xC; +0x184; +0x148` in each turn of an unrolled loop is a helper that got a pointer to the part; whole offsets from the
  object are the loop written out in the function (ObjDs2CoreTowerUpdate has one of each).
- Test data: functions that call MemNew stop alike with "did not return" as gMemNew starts as MemNewFirst: a shape puts 80006C08 at
  80092DA0 (ObjBalloonCloth.py). A `bool` after a base that ends in a `u8` needs the padding written out, clang uses it.
- `...bss.0` as a base in ours where the game names a global with its own `lis; addi` each time: define that global at the end of the
  file, after its last use (gSkySunPos).
- `fdivs f4,f6,f4` (the quotient in the constant's register) in every case of a `switch`: one `f32 part;` declared at the function's
  top and set in each case, neither a `const` of the case nor an inline helper (SkyDraw).
- A loop's counter in the lowest saved register where the game has it in r31: declare the counter of the loop inside it at the
  function's top, not in the outer loop's body (SkyCloudsDraw: 81 words became 9). Scoping one counter moves all the others.
- `mulli/lwzx` of a handle read again before each of two calls in an expanded helper: its parameter is a `const u32&` (SkyDraw).
- `hit->mWhere` loaded once more for a second inline Vec argument: `const RayHit* const where = hit->mWhere;` just before the use
  (WorldDummy).
- Test data: `w.objects['void']` in a shape is what a mocked fn_8004DDF8 (the cast to a class) returns (Flock.py: 54% became 93%).
- `mulli; subf.; bge; li 0` on the remainder without a copy: `s32 n = p->mShot; n %= 6; if (n < 0) n = 0;`; `s32 n = p->mShot % 6;`
  copies it (CalamariCruiserFire).
- `lwz r0; b; lis; addi r0; mr r31,r0` where ours loads r31 at once, and the same code expanded in the next function: no inline
  helper, the game expanded the function itself there; call it (ObjBombTargetSetStage, ObjBombTargetWreck).
- A HitInfo filled in with r6 and r7 the other way round: `hit.mSide = GetSide(ship)` and `GetId(craft)`, inline getters
  (ObjStarDestroyerBurnPlayer).
- A function that returns `new X` with a frame 8 bytes short: `X* const p = new X; return reinterpret_cast<WObject*>(p);`; and a
  constructor called with `this + n` before the table is set: that part is a base class, not a member (BlockadeRunnerNew).
- Registers off in one function only after its small table became `extern const`: leave that one `static const` (ObjTieUpdateDying).
- A field of 12 bytes `{offset, -1, function}`, tested with `fn_8004DD64`, compared with `fn_8004DD94` and called through
  `addi r12,rP,off; bl fn_8004DDD0; nop`: a pointer to a member function. Assignments: a plain struct copy from an `extern const`
  one; the call: a real member pointer under `__MWERKS__` (WalkerState::Call in Game/Walker). `fn_8004F5DC` is f32 to u32.
- `mr r5,r4` first in a thunk that seems to pass two arguments on: it passes three, the last one unused (AtatOnAnimEvent).
- `fmr f0,f1; ...; fmr f31,f0` for a kept result of a call: `f32 old; old = F();` in each block (AtatDraw).
- `li r3,0` at the end of one branch only, where the other ends with a call: the function returns that call's `bool` (AtatWreck).
- `addi r3; addi r4,r1,n` behind the last `lwz` of a struct copied for an argument: the parameter is a pointer, and the copy a
  `const T copy = box;` of the caller's own; passed by value the address comes one instruction earlier (AtatDestroyed).
- Frames 8 to 0x18 short in all functions that share a `switch (p->mState->mKind)` helper: two getters for the kind and the
  object, each with the state (and what it returns) in locals (Game/WalkerParts, KindOf and MoverOf).
- `addi r4,r3,0x10; lwz r3,0x10(r3)` for a struct copied from a field: `const Vec3* const from = &p->mField; v = *from;`.
- The registers of a whole loop off, and a value in it has the register of a variable that is dead there: the game's source used
  that variable again, `left = RandomUpTo(6);` (AtstDamage: 17 words became 0).
- `lfs` of -0.1 with other last bits than `-0.1f`: a folded difference, `(0.9f - 1.0f) * x` (FlockPlaceMember).
- `__fabs` on an int turned into a float: a misplaced parenthesis in the game, `fabs(x < y)`; keep it, with a comment.
- One of several equal clamps with its own hoisted 0 and 1, and hoisted constants or addresses in swapped registers: which of the
  clamps are inline helpers and which are written out matters; try each of them (FlockUpdate, the last 31 words).
- `bne .+8; b end` after a null check or an integer compare, once: the last part of one `if (a || !(p = F()) || p->mX != y) return;`
  with the assignments inside; separate `if`s give `beq end` (CraftSelectPutPart, CraftSelectTurnView).
- `lis; addi r0,rB,n; mr r30,r0` for a string where ours has it straight in r30: the base of the file's .data is n lower. The
  functions before it (their jump tables and strings) have to be in the unit, in the game's order (SelectCraftSet).
- `addi r3,rN,0; lwz r12,0x80(r3)` for `if (object) Delete(object, 1)`: a helper that copies its parameter into a const local
  before the test (SelectCraftDestroy).
- A saved register each for a base address and a parameter, swapped: the parameter is copied into a local at the top (SelectCraftInit).
- Colors blended with `w` and `1 - w`, then given to a call: `const f32 rest = 1.0f - w;` and a `const u8` for each part first,
  not the sums in the argument list: 46 words became 0 (CraftSelectDraw).
- `lwz r24,n(r3); addi r4,r24,0` where ours loads r4 at once: a variable shared by two cases, set through getters
  (`now = GetClass(craft)`), and the id handed on through one too (CraftSelectUpdate: 388 words became 168).
- `fabs` without `frsp` behind it: an inline `asm { fabs x, x }` helper on a `register f32` (HudTextsUpdateTimer).
- `lhz r0,2(r5); add r5,r5,r0; addi r5,r5,4`: a name at a distance counted from behind the field, `(char*)(&a->mName + 1) + a->mName`.
- "undefined identifier 'mTable'" from match.py only: it turns `XTable* mTable` of a struct into real virtual functions, so a call
  through a cast of an inherited `mTable`, or a wrapper with other arguments, has no table there. Give the class a struct with
  its own table (CraftSelectFace in Game/CraftSelect.hpp).
- `mr r3,r0` after a clamp worked out in r0, just before `blr`: the result is assigned once more on the way out,
  `s32 ahead; if ((ahead = n - 4) < 0) ahead = 0; return leader = ahead;` with a `leader` that other cases use (FlockLeaderOf).
- A frame 0x28 too small in a loop that adds two offsets to a corner: the corner is a `Vec3` that gets its three parts one by one,
  not three floats; it lives in registers all the same (SkyCloudDraw).
- Every local 4 too low in a function of a table: it has the table's parameter that it never reads, here Draw's `s32 pass`
  (SkyDraw: 129 words became 0). Compare the parameters with the table's before anything else.
- The game's function has the words of ours up to a call or a branch and then ends: config/functions.tsv may have its last
  `mtlr; blr`, or its last branch, as a function of its own. Join the two there (GroundHitLand).
- A constant's distance from `...rodata.0` off by the same amount for a whole run of tables, all else equal: the game's file has
  its type names and strings between them; not a difference in behavior (ImperialTankerGlowParams).
- `psq_st` of vertices to the graphics chip's pipe with everything else in other registers: one inline assembly function takes all
  values of a normal or a texture coordinate, not one for each (PutTextureBytes in Engine/Vec.hpp). 827 words became 2 in
  BlokePicturesDraw. Position, normal, color and coordinate stay separate statements, in a macro.
- `addi r31,rN,0x80` kept for the calls through a table, and `lwz r5,0(r31)`: the table's struct is not named after the object's,
  so match.py makes no class of it: `XFace` needs `XFaceTable`.
- `clrlwi. r0,r8,0x18` as the test and r8 passed on as it is: `s32 alpha; if (u8(alpha = s32(...))) F(alpha);`. The function's
  parameter is then `s32` too, which also moves its locals up by 4 compared with `u8` (BlokeAddPicture).
- `lis; addi` for a variable of up to 8 bytes that lies among the large ones: `extern T gList[];` above its use, the definition with
  its size at the end of the file (gImperialStormDancerAnims).
- `add r3,rTable,rIndex` with the table's address made before the shift: the element comes from an inline getter that returns its
  address, `&kTable[p->mIndex]`, and the table is `static const` (ObjBlokeUpdate).
- `lbz` again of a byte that is in a register already, only in one branch of several: a volatile read there (BlokeAddSpot).
- Two operands of `fcmpo` in each other's registers with `FAbs` as the first: the other side through an inline getter,
  `if (FAbs(a / b) < TanX())` (ObjBlokeUpdate).
- `*x = 1` into a global array, then the same local's field loaded again for the next call: the field is read through a
  reference, `const s32& stage = stages.mStage;`, by all of them; written out, the compiler keeps its value (fn_7FD2FC18).
- `addi rN,rN,1` before a call, ours `stage + 1` made anew for each use after it: `const s32 next = stage + 1;`, not `stage++`
  (TerrainAddFar).
- All matrices 4 bytes too high and the frame 8 too small, with a chain `low; high = 0.1f + low; range = high - low`: the three
  floats are declared together before the matrices (fn_7FD31EC4).
- `fdivs f1` or `fsubs f1` in a function that returns a float: the variable of the result also held the values before (fn_7FD31738).
- `li r29,1; b; li r29,0` as an argument after another call's, and a buffer one word too high: both the call and the `?:` stand
  in the argument list itself (fn_7FD30BB0).
- The first of two stores of one zero to neighbors is the later field: `red.g = red.b = 0` (fn_7FD30D98).
- Local arrays that are only indexed by constants live in registers, yet the frame still has room for them; one that a loop
  touches stays on the stack. Unused bytes next to such an array: the neighbors in registers are arrays too (`u32 lights[2]`,
  `u8 lit[2]`), and a `u8` loop counter takes 8 bytes less than an `s32` (LightChannels).
- `addi rX,r31,off` kept over a call for one field of a global struct, where the game writes `off(r31)`: go through a local
  pointer, `State* const state = &gState;` (LightChannels).
- `lbzx` for an element's first byte, then `add` and `1(r)`, `2(r)` for the rest: an inline function takes the elements as
  references, `Mix(*out, colors[a], colors[b], part)`; with pointers each byte gets an `addi` and `lbzx` (Colors).
- An address made for the arguments of a struct like GXColor, after a copy of it to the stack: it is passed by value (MeshesDraw).
- `slwi; add` of a pointer parameter and a loop's 0 index, not folded: `a[i]` stands twice in the arguments, as from a macro (fn_7FD2B2D8).
- A pointer that a first loop reads as `p[i]` in the register that the next loop counts up: the second one is `p++` (fn_7FD2BD10).
- An extra `mr r5,r0` for an argument chosen by `?:`: it was a local first, `const u32 matrix = on ? 33 : 60; F(a, matrix);`
  (MaterialKind2, MaterialKind10).
- A struct on the stack 8 bytes too high, the frame right: two of the later locals are declared before it, only assigned later
  (ScreenSprite, fn_7FD33504).
- `addi r30,rA,off` missing between a base and its later uses in a function that sets up `array[i]` field by field: one pointer
  `Thing* thing;` for all elements, assigned again before each (fn_7FD31FF4).
- Two products before the two sums (`a + x * k`, `b + y * k`): the products are locals of their own (fn_7FD32E80).
- A pointer 0xCDCDCDCD in the game's data makes every test run fail ("bad address"): a `shape` in the unit's `.py` can write the
  global itself (Engine/Material.py).
- `mulli` of a loop's counter each time where ours steps a pointer, and saved registers all through in other places: one counter or
  one index at the top of the function serves two loops or two uses (fn_7FD25E08 went from 255 to 31 different words).
- A large function right but for stack slots and saved registers: hoist all block locals to the top, let a script climb over the orders
  of the declarations, then put them back one by one while it still matches (fn_7FD24EF4: two had to stay on top).
- `stfs` after the compare of a field that was just changed: the store is in the condition, `if ((p->mFold -= x) < 0.0f)`; with
  `stfs; lfs; fcmpo` they are two statements (ObjImperialLander).
- A frame 0x28 too small where `p->mMoving.mState->mMover->mSpeed` is read five times: a getter for the field that calls the getter for
  the pointer, both with `&p->mMoving`; the getter of the pointer alone gives less than half of it (ObjImperialLanderUpdate).
- An own destructor that keeps `this + 0x80` in a saved register: cast the argument of CloseMoving to ObjectFront* and back.
- A value loaded once more at the top of a loop whose test has just loaded it, and then kept: the two reads have different types
  (`while (*const_cast<u16*>(p) != 0) { const u16 code = *p; ... }`, fn_7FD3FE64).
- An output pointer that gets a higher register than the parameters it is copied from: helpers expanded inside take it as `u16*& to`
  (fn_7FD3FE64).
- `add rA,w,x; addi rA,rA,16` where ours adds the constant to one term first: `end = x; end += w + 16;`, or `w += x; w += 16; end = w;`
  when the terms are computed long before (fn_7FD3EB1C, fn_7FD3F54C).
- `beq end; ble +8; b end` for a range test: `if (n == 0 || n > kMax) return;` (Engine/ImageBanks).
- The constant of a mask loaded again for a second test of the same bits: `s32(x) & s32(kMask)` there (Engine/TextureCache).
- A constructor expanded in the same file but called from others: `inline` on its definition for this compiler only (Engine/TextBox).
- For clang, `u8(f)` of a float beyond 255 is anything: `s32(f)` first, then cut it, matches as well (fn_7FD3F46C).
- A limit's constant and the result it limits in one float register: one variable for both, `f32 step = 10.0f;
  step = k * FClamp(x, 0.0f, step);` (Engine/MainLight).
- The last store of a new object goes through the other copy of its pointer: `T* other = p->mOther = new T;` (fn_7FD3F140).
- `mulli`-free running sums in a loop, with a frame 8 or 16 too small for named steps: products of the counter through small inline
  helpers, `const u32 even = Low(i);` (fn_7FD406C8, 21 words down to 7).
- Saved registers in another order, nothing else: all locals at the top, then a script that changes the order of the declarations and of
  independent assignments a little at a time, keeping the best. It found fn_7FD3CBEC (36 words) and fn_7FD276CC in minutes, where
  reasoning about it had not.
- `every > 1 && n % every != 0` with the remainder in its own register: `if (every > 1) { const u32 rest = n % every; if (rest != 0) ... }`
  (ShadowNeedsDraw).
- `li r29,0` early, stored into many fields and used again after calls (`mr r4,r29`), where ours loads 0 again: the later `there = false`
  is in an inline helper that returns the bool (IsOffered in Game/HangarCraft); `false` in the function itself is loaded again.
- `c ? A : B` with the enum constants of a C library compiled as C++ takes one more copy: make them `#define`s, as the library has
  them (System/Inflate). An `extern const char x[];` in front of its definition puts the text in .data, without it in .rodata (InfTrees).
- `const s32 kinds[2]`-like arrays kept on the stack though only indexed with constants (`stw r0,c(r1)` in each case, `lwz` after the
  switch), ours in registers: `volatile` (HangarCraftMakeEngines); a loop over them is not unrolled here.
- A frame that lacks 8 to 24 bytes with every instruction right: each small constant loop that was unrolled whole (`for (i...8) code[i] =
  '-'`) leaves its counter there, once if the loops share `i` and once per loop if each declares its own; a `const bool on = Has(flag);`
  in an inline helper leaves one word per use (Game/FrontEndOptions, PasscodesInput).
- `li r31,0; mulli r28,r31,size` in front of a loop where ours copies the zero (`addi r28,r31,0`): the element is taken in an inline
  helper that gets the owner and the index, not a pointer to the element (FrontEndShowScreen).
- 0.64 loaded as 0x3F23D70B, not 0x3F23D70A: a folded product, `0.8f * 0.8f`.
- A branch back into the end of an earlier `if`: `goto` with a label there; equal endings are never joined otherwise (VideoConfirmInput).
- `addic. rA,r1,off; bne; mr rP,rQ` on the address of a local array: an inlined helper's default, `if (wanted == nullptr) wanted =
  &set->mWanted;`. With `if (!wanted)` or `?:` the test of a known address goes away (Game/SoundGroups, SoundUnloadLevel).
- The same global struct copied into two others by way of the stack, a slot for each source and the frame no larger than that: name
  the global in every assignment, `a = kMode; b = kMode;`; the compiler makes the copy. A local of your own adds a second one
  (VideoSetProgressive).
- Two loops one after the other, counter and another variable swapped all through a large function: here `for (s32 i ...)` twice,
  not one counter at the top (SoundLoadLevel, 22 words). `lwz` of the same thing in an inlined helper's saved registers: try the
  orders of the helper's own locals, declared at its top (UnloadGroups: 1 of 24 orders matched).
- A bss array outside the file's pooled base though it belongs to the file: `extern` before the function, defined after it.
- `li rN,0` for a call's argument in both branches of an if: a `u16` variable that each branch sets last (VideoCopyPicture).
- A frame 16 bytes too small and two locals 12 too low, in a function that counts places in rings on: an inline helper that gets the
  address and the count, `static inline void Advance(volatile s32* place, s32 count) { *place = (*place + 1) % count; }` (VideoEndFrame).
- `mullw rD,rA,rB` with its operands swapped and nothing else, where the same product is stored twice: write the second one the other way
  around, `lines * line` and `line * lines`; the compiler still works it out once and takes the first one's order (VideoInit).
- A mode struct copied by way of the stack into several fields, with a frame 0xE0 too large: no local for it; inline helpers that take
  the global as `const T& mode` and assign it, one per source (VideoInit).
- `lwz r4,total; subf r0,start,r3; add r0,r4,r0` after a call, ours `add r0,r0,r3`: `const u32 now = F(); total += now - start;`
  (VideoWaitForRoom).
- Two ints turned into floats for one call, the constants loaded in another order: the one that comes from an if or `?:` goes into a
  local `const f32`, the other one stays in the argument list (VideoSetView: f32 14 words down to 0, both as locals 12).
- `lwz rA,count; lwz rB,place; addi r0,rA,-1; add rB,rB,r0`: `(place + count - 1) % count` with a count that isn't volatile, written
  without parentheses; with them ours adds first (VideoWait).
- A loop over a list with a count whose walk starts at the list itself, not at an index worked out: name the element's pointer first,
  `Part* part = &list->mParts[i];` (WireFrameDrawParts).
- One f32 in f1 all through a long function: a single variable, set again for each part, that is once a call's first float argument
  (WaterLookSet).
- `neg; addic; subfe; clrlwi` for a flag that is passed or returned: the flag is a `u8`, turned into the bool of the parameter. `flag != 0`
  leaves the `clrlwi` out; `!!flag` on a bool gives it only in some runs of the compiler (Game/Atmosphere).
- The same source matches in one run and not in the next: the compiler does that. Run match.py a few times and look for a form that stays.
- `addis r0,rX,0; cmplwi r0,0xffff`: an `s32` compared with 0xFFFF; a `u32` has the `cmplwi` alone (fn_7FD50CF8).
- A function with a `goto` is never expanded by `-inline auto`, but it is with `inline`: the body in a `static inline`, and thin
  exported functions around it (Game/Sounds, PlayNearOrFar).
- `lwz; cmplwi 0x4780; lwz` of the same field with no store between: the field is `volatile` (SampleStream).
- `x = Check(x)` with a frame 8 too large: a `static inline` around the library's call, `return sndFXCheck(voice);` (Game/Atmosphere).
- Only a frame 8 too small around expanded helpers: a constant argument that was a local before, `f32 pitch = 1.0f; Start(..., pitch);`
  (EngineSound). 8 too large: a loop that finds something belongs into the function itself (SampleStreamRead), a one-line helper is a
  macro (SampleStreamCallback).
- `lis; addi` of a global twice, once in front of a loop, where the game has one base for both: the file defines the global (SceneTracks).
- Helpers three deep stay calls with `-inline auto`: give the outer one's body to the caller, or the inner one's code to the middle one.
- A getter that returns a pointer, `*Seq(track)`, loads the field again where one that returns the value doesn't (Game/Music).
- `cmplw` against 0 instead of `cmplwi`, or a comparison with 0 that ours drops: `u8 lowest = 0;` in a local that isn't const (Game/Music).
- A global or file static of ours whose name config/names already has for another address: match.py compares with that address ("1
  words" on a `lis`), so names must be unique over the whole game (kFootBones in Game/HangarPilot).
- Frame too small around inline helpers, nothing else wrong: three locals in a setter, `f32 x = 0, y = 0, z = 0; v->x = x; ...`, give
  16 bytes; a getter with a pointer of its own, `const T* const p = gThing.p; return p ? p->x : 0;`, 8; `static inline X* NewX(owner)
  { return new X(...); }`, 8; `&At(system->GetPos(), i)` for `&system->mPos` 16; an accessor for each element of an array of
  pointers, `SphereOf(object, i)->field`, 8 for all (Game/HangarPilot, Game/VaderCape).
- A call that `-inline auto` should expand but the game doesn't, while it does elsewhere: it is inside an explicit `static inline`
  helper (HangarPilotSetGait in Stop()).
- `li r0,0` kept twice around a switch that sets a byte: the switch is a helper that writes through a pointer, and the caller sets the
  byte to 0 first (Game/HangarPilot).
- `base->mData` loaded again for each part of an element: name the element first, `const Vec3& held = At(v, i);` (VaderCapePose).
- `li rA,0x8f` in front of two nested loops and `addi rA,rA,0xd` at the end of the outer one, next to a second register that counts from
  0 in the same steps: a variable of the source, not `row * 13 + 0x8f`, which ours works out from the other (VaderCapeOpen).
- Ten copies of a loop's body, then the rest as a loop whose set-up stands at the function's end: the first two elements are copied by
  hand and the loop begins with `i = 2` (ObjScroller).
- Zeros hoisted out of several loops copied from the first counter (`addi rN,rI,0`): one counter for all of them (ObjScroller).
- `stw rN,8(r1); lwz rM,8(r1)` after `new` where the parts are made one by one: a real constructor of a class with an empty base that has
  a constructor and a destructor; a local that keeps `this` spoils it (FrontEndNew).
- A frame 0x40 too small in a function that makes many objects: the helpers that make one and set it up each keep it in a local (FrontEndInit).
- `add rBit,rParts,rBit` with the later product first: `Part(part) + Mission(mission) + number` with an inline getter for each product;
  written out, in locals or in one helper the operands stay the other way round (SceneSeen).
- `addi rAny,rI,0` between a loop's zero counter and a flag: the loop is an inline helper that returns the flag, the counter declared
  before it, `s32 i = 0; bool any = false; for (; ...)` (fn_7FD55234).
- Everything of a function in other registers, `cmplwi` on a loop's counter, and a field set to 0 with the counter's zero: the loop
  is a small inline helper with a `u32` counter; the short loop after it was written out by hand (ProgressClearPilot).
- Loads for a call in another order (`mr r3; lhz r5; mr r8` for `lhz r5; mr r3`), `lfs f1` first: the float parameter stands further to the
  front in the declaration. `lfs`/`lhz` order at a call shows the place of every float parameter (SceneCue, RocksReplace).
- A second float in f30 where the game has f31 again: the function's own parameter is assigned anew, `dt = left / 24.0f;` (fn_7FD541FC).
- A local that is set once and read once takes a frame slot where it is declared, so a gap between two known structs tells the block it
  is in: `u8* const cameras = base + offset; gScene.mCameras = (T*)cameras;`, `const s16 paused = object->mPaused;` (Game/ScenePlayer).
- `x += y; if (x < z)` that reloads x: `if ((x += y) < z)`.
- A clamp with the value loaded after its limits, in the variable's own register: F_SET_CLAMPED and F_STORE_CLAMPED in Engine/Vec.hpp.
- Two saved registers swapped around `while ((x = list->mFirst))`: `while (list->mFirst) { T* const x = list->mFirst; ... }`.
- `lbz; clrlwi.; cmpwi` on a byte that is then compared signed: `const s32 code = u8(s32(*p++));` (ObjCreditsMakePage).
- A function that reaches a global through the file's pooled bss base matches only in the unit that defines that global: join the
  units (VideoSetProgressive, in Engine/Video with VideoKeep).
- A frame 8 bytes too small around `row == rows - 1`: the last row comes from a getter, `row == LastRow(p)` (SpecialFeaturesInput).
- An init function of an object where the registers of the object and its record are swapped: the first parameter is the class itself,
  `XInit(X* x, const LevelObject* record)`, not `WObject*` with a cast inside. In AtatInit the record needed a local copy as well.
- A New one level too deep for the game (a constructor called that the game expands, a sound's for example): write that constructor's
  body out in the class around it, as in NewLoopSound (Game/Turret.hpp). `return reinterpret_cast<WObject*>(new NewX);` has a frame 8
  smaller than with a local.
- A frame 8 too small in an init function: `return new AnimHandler(x, 3, 1, x->mModel);` in an inline, or a getter with a local of its
  own, `const WeaponData* const data = WeaponDataOf(n); return data->mSpeed;` (AtatInit, AtstInit); a parameter copied into a const
  local before it is stored (ObjCutsceneCraftInit).
- A function expanded where the game calls it: define the caller above it in the file (AtatInit, ObjImperialLander).
- A field read twice through a cast record keeps its address in a register; through a pointer that the struct already has it doesn't.
- Strings or tables off by the size of a constant of ours from the start of .data: `static const` moves the constant to .rodata
  (ObjDs2FireInit).
- An unused-looking out-of-line copy of a helper that is expanded everywhere: `inline` without `static` makes the compiler write it out
  (ClipSlab in Game/TerrainRay).
- A struct kept in memory (every field stored, then read again) that ours holds in registers: its address went through a local pointer
  first, `T* const reached = &results; Fill(reached);` (TrainingSetup).
- A gap of 4n bytes above a local, or `li r25,2; addi r24,r25,0; ...` for flags that are all set alike: a small array filled in a loop;
  the array ends up in registers but keeps its place in the frame (ResultsSetup).
- `mulli` right after the call and `add r25,r3,r25` after the second one: `const u32 whole = F(x) * 60; u32 sum = G(x); sum += whole;`.
- A nested call as an argument is worked out before a plain one. When the game takes them in order, wrap the plain one in an inline.
- `lbz r4; cmpwi r4; addi r4,r4,-1` where ours uses r3: the helper changes its own copy, `long next = x; if (next == 0) next = 4; else
  next--; return next;` (PilotsInput).
- The New, Init, Destroy and Load functions at 7FD8xxxx to 7FD9xxxx belong to the file of their class, whose other functions are at
  7FCFxxxx to 7FD2xxxx: only there do their tables, strings and pooled bases come out right (ObjXWing, ObjAtpt).
- Both an object's table and its lights' table reached from one symbol, with other parts stored in between: the object is a MEMBER of the
  struct that is made, not its base, and SetTable stands in that struct's own constructor (NewAtpt in Game/ObjAtpt, NewMawTrain).
- `if ((x->mNext = gFirst)) x->mNext->mPrev = x;` where the game compares the register it stores and then reads the field again
  (MawShieldCoreInit); as two statements the field is read first.
- A state struct set from a constant with a frame 0x10 larger: it is copied through a local first, `const AtptState walk = kStateStart;
  atpt->mState = walk;` (Game/ObjAtpt).
- Parameter tables reached from the same base as the strings: leave out their `const`, so that both are in .data (Game/ObjXWing).
- Partly unrolled clearing loops whose start is still tested: `long i`, not `int` or `s32`.
- `mr` where the game has `addi rN,rM,0` for the kept parameters of an Init function: they have the derived types in its declaration;
  a cast of a WObject* or LevelObject* gives the `mr` (FlockInit).
- A New function whose frame is 8 too small: `NewX* const x = new NewX; return reinterpret_cast<WObject*>(x);`. One where our compiler
  expands a constructor that the game calls: put the `new` in a `static inline` helper of its own (ObjTieNew).
- A constructor's calls to ShipGlowNew and the like expanded by us: they are defined above it in our file, move them below (ObjSkyhopperNew).
- `lis; addi r0; mr r3,r0` for the address of a function as argument: in a local function pointer first (FlockInit).
- An object whose lights have a table of their own behind its table: base object and lights as members of a struct without virtual
  functions, SetTable for both in the constructor's body, and no common base class for several of them, which is one level too many
  (AcademyRadarNew). If more parts follow, a small member between them sets the tables in its constructor (ObjShuttleNew).
- Bytes of an array cleared from the last to the first through one address: `known[0] = known[1] = known[2] = false;` (DeathStarTurretLoad).
- `lwz` at base + offset of a table, all off by the same distance: the order of the tables in the file (DeathStarTurretInit).
- `beq` twice in a row to the same place: the pointer is tested in the outer condition and again inside (MawBaseDestroy).
- A search loop with its test at the top and `b` back at the end, `while` of ours tests at the bottom: `for (n = Next(0);; n = Next(n)) {
  T* const x = Get(n); if (!x) break; ... }` (MawShieldGensLink).
- Two accesses `mList[mCurrent].mX` in one statement, each through its own helper with a pointer: only the setter keeps the index in a
  local, `const u8 pilot = progress->mPilot; progress->mPilots[pilot].mPoints = points;` (BriefingUpdate). It decides which copies of
  the index and the base are kept across the whole function, 500 words here.
- Element fields reached by separate loads of row and column every time, no kept pointer: write out `sTable[sRow][sColumn].mX`; a getter
  that returns the pointer, called again each time, gives `lwzu` and a reload instead (BriefingShowPrice, BriefingUpdate).
- `subfic; addic; subfe; clrlwi.` in a condition: `if (x && !(runs = Runs()))`, an assignment negated in place (LetterRing, Briefing).
- `u8(f32(from) + part * (f32(to) - f32(from)))` with the byte loaded three times: the expression stands there for each field; through
  a helper with parameters it is loaded once (BriefingLightMix).
- A table's index read once and used for two different records: small getters that take the index (`MedalAt(mission->mMission)`).
- Strings that must come before the function's static locals in .data: `static char sName[] = "..."` above the function (BriefingOpen).
- A float argument loaded one instruction too early before a call: the pointer argument after it comes through an inline getter
  (BriefingCameraOpen).
- Everything right but struct slots 4, 8 or 12 bytes too low, or `fadds x,const` with swapped operands: a plain `f32 height = 150.0f;`
  (not const) that is read once or twice keeps its 4 bytes where it is declared and gives `x + height` the other operand order; the
  literal and a `const f32` don't (FrontEndParts, FrontEndSymbolDraw, FrontEndMedalUpdate). `f32 seconds = a; f32 minutes = seconds / minute;`
  counts for three.
- `mullw` in every turn of a loop where ours adds a step: the size is a `u32`, the counter an `s32` (fn_7FD775E8).
- A conversion of a float to an int that nothing reads, kept as `fctiwz; stfd`: `s32(F(&count));` as a statement; assigned to an unused
  local it disappears (MissionResults).
- `subfic; addic; subfe; clrlwi.` before a branch, the other way: an inline helper that returns `x != kNone` as a `u8`, tested with
  `Runs(p) == false`; `!Runs(p)` is folded into the compare (fn_7FD789D8).
- `bne body; bge body; b end` at the start: `if ((a && x >= 5) || (!a && x < 5)) return;` as one condition, not two ifs (fn_7FD76A34).
- A static initializer that copies structs from .data into a table: the table's elements are `static` structs that aren't const, named in
  the initializer; const ones go to .rodata (FrontEndWipe, FrontEndParts). The game's own were pointers to member functions.
- clang puts a derived struct's first bytes into the tail padding of its base, CodeWarrior doesn't: write the padding of a base out.
- `while (true)` and `for (;;)` around the same body give the temporaries of the inner loops other registers: try both when only those
  differ (HeightTerrainLists).
- A pointer or an index that the function needs once more after its loops: assign it to the loop's own `i` instead of a new local,
  4 bytes less in the frame (HeightTerrainLevels).
- `x += b` against `x = x + b` with the parts reversed: distances made into pointers match as plain assignments with the member written
  out twice, not through a reference or a pointer to it (HeightTerrainLocate).
- A tiny `const f32 part = ...; const f32 range = ...;` inside a loop, both used once in the next expression, brings hoisted constants
  into the game's registers where the single expression does not (HeightTerrainRoundOff).
- Two or more saved registers of a loop rotated among each other (pointers against counters): declare the counters before the
  pointers, inner one first, `u32 column, row; Vec3* points = ...; for (row = 0; ...)`. The last declared gets the lowest register of
  the group (ProjectionUpdate, 12 words to none).
- The locked cache or another constant address as `lis rP` kept over a loop, ours adds it anew in every turn (`addis rN,rOffset`): a local
  pointer that is NOT const; `T* const p` is replaced by its value (ProjectionUpdate).
- `li r0,255` for two color bytes stored after the computed alpha: the assignments stand in the order r, a, g, b (ProjectionUpdate).
- Two operands or two calls of one kind that end up in each other's registers, with `?:` for one argument each: a helper that returns the
  `?:` result, called inside the arguments, `f(Text(ByUpgrade(4, 10, 9)), Text(ByUpgrade(5, 12, 11)))` (BriefingCraft's constructor).
- `(row << 4) + column` and `row * 16 + column` give `add` its operands in opposite orders when the compiler steps the row's part;
  `row * 16 + (column + 16)` with an `s32` column under a `u32` row keeps the two sums apart (ProjectionMakeList, 14 words to 4).
- The memory of `new T` in the register below the one expected, T with an out-of-line constructor called as a function: a wrapper class
  with an empty base that has a constructor only, no destructor, `new NewMovie` stored directly (ProjectionWheelOpen).
- A value divided and used on as the step of a loop, one register too many: the parameter itself, `size /= n;`, not a new local (MovieUpdate).
- A frame N bytes too small in a function of k equal expansions: each setter through a pointer gives 8 bytes per call where many are
  expanded, each getter or `const Id id = p->mId;` 4 per expansion; count N / k (ProjectionWheelUpdate, fn_7FD865C0).
- A struct constant copied to the stack twice: `f(1, GXColorS10(kConst))` with a `static const` of the file, in this order of slots; through
  a reference or a local the two slots change places (ProjectionDraw).
- GX writes through one-line inline functions (`PutIndex(u16)`, `PutTexCoord(f32, f32)`) let the loop unroll as in the game; written out,
  or with casts at the store, it stays rolled or gets a big frame (ProjectionMakeList).
- `while (f(&a, &b), a != nullptr)` keeps the two in registers; `while (f(&a, &b), a)` leaves them on the stack (Movie).
- Fields read again after every use: `volatile` ring indexes shared with an interrupt (Movie).
- MusyX (0x8000B000 to 0x80027000) was C with `u32` as an `unsigned long`. Our `u32` is an `unsigned int`, and the compiler treats a mix
  of the two in its own way: `add r3,rBase,rI; lwz rN,0(r3)` for ours `lwzx rN,rBase,rI` in `if (a[i].next != -1) f(a[i].next)`
  is a field compared with a literal of the other type: write `0xFFFFFFFFUL` (or `255UL`). `li; addi rN,rM,0` copies that ours lacks can have the
  same reason. The whole library so far: `"mwcc": ["-inline", "auto"]`, clang with `-fno-inline-functions` (Musyx/Stream).
- MusyX was C: `x == 0` and `!x` are ints there (`neg; cntlzw; srwi 5` for our `rlwinm rN,rN,27,24,31`; `neg; addic; subfe` without a
  `clrlwi`). `#pragma bool off` after the includes does that; `"-bool", "off"` for the unit fails on `bool` in our headers. The .cpp
  itself can then have no `bool` (Musyx/MacroCommands).
- Its `s32` was a `long` too: two registers swapped among short-lived values can come right when just those locals are `long`; a
  clearing loop with a constant count keeps its test of the start (`li r5,0; cmpwi r5,0x200; bge`) with `long i`.
- `or; clrlwi rN,rM,16` for ours `rlwimi`: two bytes put into a `u16` in two steps, `u16 id = u8(a); id |= u8(b) << 8;`.
- A register shared by `x & 0xFF` as a first argument: `voice->mId & 0xFF` and `u8(voice->mId)` are scheduled differently in a long
  list of arguments.
- `static T* sFound; if ((sFound = Find(..)) != nullptr)`: `cmplwi; stw; beq; lwz`. In two statements the store comes first.
- `clrlwi r6,r29,16; rlwinm r0,r29,26,22,31` after a load instead of before it: `s32 page = id >> 6` without a needless `& 0x3FF`.
- An envelope or another small struct whose fields are only worked with in registers still costs its size in the frame: use the
  struct, not single locals (MacroSetPitchEnvelope).
- A function that calls itself is expanded into itself once with `-inline auto`; `#pragma auto_inline off` ... `on` around those that
  call themselves plainly (Musyx/Stream).
- The console's own library (0x80027BA0 to 0x8002C700, the OS part) came out of the same compiler with `-O4,p` too, as C with `long`
  integers. `"mwcc": ["-inline", "auto", "-bool", "off"]` where one function shows up inside another of its file (Sdk/EXI).
- Its files begin with assembly functions, which switch the peephole pass off for the rest: C functions behind them match only when those
  are real `asm void f() { nofralloc ... }` in the same file, in their order (Sdk/OSContext, Sdk/OSCache, Musyx/ReverbHi).
- A name in the middle of an assembly function: `entry Name` inside, `extern "C" void Name();` before it, its address in config/names.
- Low memory and hardware registers: `lis rN; addi; lwzx` and one register kept for several are a variable placed there,
  `volatile u32 gRegs[] : 0xCC006800;`, under __MWERKS__. A cast of the constant folds the offset instead (`addis; lwz off`) (Sdk/EXI,
  Sdk/OSContext, Sdk/OSModules).
- `0x40a20008` for ours `0x40820008`, though both read `bne .+8`: the branch has a hint, `bne+` in assembly (Musyx/ReverbHi).
- A constant pointer loaded from at once (`lis r3; lwz r0,0x60(r3)`) and made in a saved register behind it (`addi r20,r3,0x60`): the
  test uses the constant, `T* to; to = kAt; if (*(u32*)kAt == 0)`, later lines the variable (Sdk/OSInit).
- A `static` table is compared under the name of a variable of any unit: `sPriorities` was somebody else's. Take a longer name.
- The SDK's libraries from 0x8002C704 to 0x80031CFC (OS, SI, DB, MTX, GX) were C, all built alike: `"mwcc": ["-inline", "auto", "-bool", "off"]`, clang
  with `-fno-inline-functions` and `-fwrapv`. `-bool off` makes comparisons and `!x` ints: without it extra `clrlwi rN,rN,24`. OS.hpp then has
  `false` and `true` as numbers; headers that use `bool` don't compile with it, so the units of MTX and GX leave it out (Sdk/OSReset, Sdk/GXInit).
- `rlwinm; or; stw 0(rN)` through a kept address (`addi rN,rGx,8; lwz r3,8(rGx)`, or `lwzu`): a macro `(field) = ((field) & ~(mask)) | (value)`;
  an inline function with a pointer orders the arguments another way and enlarges the frame (Sdk/GXFifo).
- A loop unrolled 2 or 4 times where ours is fully unrolled: each `do { } while (0)` of a macro counts for the size, so nest them, one around
  each write to the FIFO and one around the whole command (GXInit, 994 words to 143). A local in such a macro is 4 bytes of the frame per use.
- A register that takes one mask after another without being merged: `at = at & ~31; at = at & ~kWrapped;` as statements after
  `u32 at = Physical(buffer);`. `half = half * kRadians` matches where `half *= kRadians` and one expression don't (MTXPerspective).
- An address put together from two halves and then changed: the halves in a local first (`u32 at = CpRead(i); x = Virtual(at);`), 5 words (Sdk/GXFifo).
- `cmpwi 8; beq; cmpwi 9; beq; cmpwi 10; beq`: `if (x != 8 && x != 9 && x != 10)`; with `==` and `||`, or a switch, it becomes a range check (GXInit).
- `li r4,1; b; li r4,0` straight into a `u8` argument: a `u8` local set in `if` and `else`; `?:` adds `clrlwi` (GXInit).
- `addi rN,0xdc; lwzu 4(rN)` for fixed low memory: a variable at an address, `T gX : 0x800000DC;`, under `__MWERKS__` (Sdk/OSThread).
- `addi r3,r31,0` for a call's first argument where ours has `mr`: the member's address in a local first (OSCreateThread).
- An `asm` function of the game with a prologue of its own that follows from its arguments: `fralloc` as its first line (RebootRun).
- Two loops with the same inline helper whose registers are swapped: the global list through a local pointer in the helper (OSResetSystem);
  a loop that calls something, in a `static inline` of its own, saves a second copy of `li rN,0` (SIInterrupt).
- MusyX was built with `long` for its 32-bit numbers: 40 to 60 words of registers only, in a unit where the code is right. Set
  `"mwcc": ["-inline", "auto", "-d", "LONG_WORDS"], "flags": ["-fno-inline-functions", "-DLONG_WORDS"]` (include/types.h), and
  `#pragma bool off` for `a && b` kept in a word without `clrlwi` (Musyx/Voices, Musyx/Macro).
- `T* const p = &list[i];` in an expanded helper shares the register of the next call's argument; without `const` it gets one of its own
  and `addi r3,r5,0` at the call (MacroSendMessage, 99 words).
- A field read twice in the game where ours keeps the first value: it was compared with a literal of the other type, `item->mNext != 0xFFFFFFFFUL` (GroupItems).
- `u8 number = x->mId;` and `x->mId & 0xFF` give other registers than `u8(x->mId)` in a `u32` local: try all three (SynthVoiceIsLast).
- `u8(word >> 8)` written out in the argument, also where the parameter is u8 already, decides which registers hold the parameters (MacroArithmetic).
- One function's base for constants set up at its start: every array of the file from the first one used needs `= {0}` under `__MWERKS__`; a
  struct for all of them gives other addressing (MacroRun).
- Only the frame's size is left: each local of an expanded helper, and each argument that is an expression, is 4 bytes. Compare the offsets of the
  variables that do live on the stack with the game's to see on which side of them slots are missing (MacroRun, 5300 bytes).
- `-bool off` in a unit whose headers use `bool`: add `"-d", "bool=int", "-d", "true=1", "-d", "false=0"` to `"mwcc"` (Musyx/Synth).
- A frame 8 bytes too big around an inline helper's result that is tested and returned: `u32 same; if ((same = Helper(x)) != kNone) return same;`
  instead of a `const u32` with an initializer (SynthStartLayer).
- One stack parameter in the wrong register and all others shifted by one: the inlined helper returns `s32` and its result is kept in a
  `u32`, or the other way round (SynthStart, SynthStartKeymap).
- `addi rX,rY,0` that ours merges away, the copy then changed step by step: the rest of the work is an inline helper that changes its own
  parameter (SynthUpdateSlow, PitchFor).
- Loops over the same array in the cases of a switch, counter and pointer swapped from one loop to the next: each case has its own block
  with the two declared in its own order (SynthPauseVolume).
- `li rN,0` twice at the end of a long init function, and a high register for the zero that later loops share: the last loop, with a `u8`
  counter, is a small static function that `-inline auto` expands (SynthInit, ClearJobs; 68 words to 0).
- A file's own `static` variables for the test runs: clang keeps its copy out of the game's memory. `static` under `__MWERKS__`, `extern` otherwise,
  with the name in config/names (Musyx/Service, Musyx/Hardware, Musyx/HwDolphin).
- A 64-bit shift by a variable calls `fn_8004FA70`: a macro that writes `x >> n` for the game's compiler and the call for clang (Musyx/MidiCtrl).
- The same long `switch` in both branches of an `if`: a macro, the loops in it as inline helpers (fn_80023524).
- `T* to = c ? a : b;` and then `to[i]`: the array's address is made straight in the register; walking pointers add a copy (fn_80023C1C).
- `li r0,0` and `li r4,1` in the wrong order in a row of plain stores: of the variables only those that an interrupt changes are volatile, and
  the first `= 1` stands before the first `= 0` (fn_80026ADC).
- Inner loops over a part of a `[3][3]` array: `a[0][c * 3 + k]` keeps `c * 3` as a counter of its own and adds the object's address late;
  `a[c][k]` makes a walking pointer (ReverbHiCreate).
- A `"globals"` range in a .json gives a whole array one number. For its elements: a builder of a struct that is a global variable, checked
  with `at == w.b.g.find('gSynthInfo')` (Musyx/MidiCtrl.py).
- `#pragma bool off` around single functions (`on` after them) where a unit has functions that return `bool` (Musyx/Emitters).
- A value clamped with a `float; fctiwz` stored again in the else branch and no `clrlwi`: `if (u8(x) > 127) v = 127; else v = u8(x);` into
  a `u8` local, not `?:`, which gives an int. Converted once more before the test: `v = u8(x); if (v > 127) v = 127;` (SetEmitterControls).
- Operands of `fmuls f5,f2,f29` with a constant kept in f29 for a whole loop: `v * step` with a local `step` set inside the loop; the literal
  itself comes first whichever way it is written. The place of its declaration moves the arrays and structs in the frame (HearEmitter).
- `f27..f31` full of copies of 0.0 before a loop: the sums are cleared after the first store of 0.0 (`*volume = 0.0f; a = b = c = 0.0f;`).
- Constants of a loop loaded in another order: they come in the order of the statements that use them first. One product in a named local,
  the other written into its conversion, can do both this and the frame (UpdateDoors).
- `stwu rN,off(rA); stw rA,0(rB)` in two branches with one register off: a pointer to the new entry, set in each branch (AddEmitterStart).
- `127.0f * volume` written out twice instead of a named result, small results in an `f32 parts[2]`: other float registers and no `fmr`.
  Two arrays give `add rX,base,i; lfs off(rX)` where one with `[i + 4]` gives `addi; lfsx`. An inline helper's float parameter costs 4 bytes
  of frame at each use, a macro none (Musyx/Volume).
- A static array that only one function writes: clang drops the stores and check.py reports them. Name it and leave out `static` (DspCtrl).
- An argument worked out again in each branch of an expanded helper: a parameter that is read once is put in as it was written. When the
  game has it once, in front of the branch, the helper assigns to that parameter (Musyx/Seq, SetProgram).
- `li 8; b; li 5; mr rX,r0`, twice, for a size by two flags: `if (a) size = b ? 8 : 5; else size = b ? 8 : 4;` with the other assignments
  written out in both branches (KeyTrackFollow, KeyCursorInit).
- Two `addis` on one address where ours adds the numbers: the first sum as a pointer, `u32(reinterpret_cast<u8*>(p) + 0x10000) - 0x80000000` (VMSetup).
- 64 stores with a counter of 128: two nested loops, the inner one of 8 unrolled as a whole and the outer one eight times (VMInit).
- `li r0,0; addis r3; mtsr; mtspr`: an inline function with `register` parameters around the `asm`; a macro takes other registers (VMInit).
- An index whose register is off by one or two everywhere: `if (const u16 bone = ...)` instead of a local before the `if` (ModelBodyLight).
- `addi r1; lwz r0,4(r1); mtlr r0` at the end, in that order: compiled with GC 1.1p1, as the debugger's part (TRK) is; 1.2.5 can't (Sdk/TrkVectors).
- SDK sound and controller libraries (PAD, DSP, AR, ARQ, AI; 0x8003D2B0 to 0x80041DE8): GC 1.2.5 with `-inline auto -bool off`.
- `ori r0,r0,0` among register writes: a constant 0 came in as a parameter of an expanded helper (`bytes >> 16` with bytes = 0x20); written in
  place it is folded away. `u16(x >> 16)` and `u16(x & 0xFFFF)` instead of the bare forms put the spilled halves in the game's slots (ARCheckSize).
- `lhz r5; and; sth` where ours reuses the base register for the value: read the hardware register into a local first (`const u16 control = ...`).
- A store to a fixed address one place too late in the schedule: write through `*reinterpret_cast<u32*>(0xC00000D0)`, not a placed variable.
- `mr r30,r3` in another saved register after a call: declare `BOOL enabled;` at the top of the block and set it later (AISetStreamPlayState).
- A global channel number used directly everywhere: the compiler keeps it in a register until the first call and loads it again after each
  one. A local copy adds an `mr` and other registers (PadTypeCallback).
- `x + 0x440000` gives `addis`, `x | 0x440000` gives `oris`.
- A global that starts nonzero and changes while the library runs: a definition for the game's compiler, `extern` for clang, or the test runs
  don't reach it with `"globals"` (STARTS_AS in Sdk/PadDriver.cpp).
- The memory card library is C with `long` numbers and automatic inlining, `"mwcc": ["-inline", "auto", "-bool", "off", "-d", "LONG_WORDS"]`.
  There a loop to 12 keeps its first test (`cmpwi i,0xc; bge`) while the game has none and stray `b` after the end: the bound is an
  `int` as a `long`, `i < s32(sizeof(card->mId))` or an `int` counter, not `i < 12` (CARDMount).
- The same library: `addi r6,r5,0` before a call, or a frame 8 bytes too small around it: an argument worked out by a `static inline`
  or kept in a local first, `address = AddressOf(card, dir); return Erase(slot, address, ...)` (CARDDir, CARDBlock).
- An inlined loop's result in another register than the variable it began with (one `mr` too many): the helper changes its own
  parameter instead of copying it into a local (CARDUnlock).
- `addic. r0,r1,0xc; bne` after a call: `&local == nullptr` in the source (CARDCheck).
- The message in match.py's margin is the only place where a wrong division shows: 8004F638 is `__div2u`, 8004F724 is `__div2i`. "match" does
  not compare them. OSGetTime returns a signed number, so `OSGetTime() / x` calls `__div2i` (CARDCreate, CARDWrite, CARDStat, EXIProbe).
- The card library again: `nor; add; and` instead of `andc` is `u32(a + size) & ~(size - 1)` (CARDReadCallback); the array first in a local,
  `dir = ...; entry = &dir[n]` (CARDSeek, 8 words); every local of a callback declared at its top (CARDWriteCallback).
- Frame 4 bytes too small for each step of a transfer: the helpers return a constant `true` and the caller collects it,
  `failed |= !Wait()` (Sdk/DebuggerPort, built without `-inline auto`).
- The debugger (Sdk/Trk*, GC 1.1p1): `lis; addi` of a global again after a call while our compiler keeps the address: the variable is `extern`
  in this file. `clrlwi` too many before a u8 argument or in a `? :`: `"-bool", "off"`, a local or result that is u8 already, and
  `f(read ? u8(0) : u8(1))` instead of a local. `add; addi -1` for an end: `start + (size - 1)`.
- `li r0,0` shared by two u8/u16 stores and a flag that follows: the flag is `const s32 flag = a && b;`, not `flag = 0; if (a && b) flag = 1;`.
- GX behind GXInit (Sdk/GXAttr to GXPixel): `#pragma bool off` after the includes; a command is 0x61 and then the value read directly, only GXInit
  and the draw-done command take it into a local first. A file whose callers keep calls to small functions was built without `-inline auto`
  (GXTexture, GXBump), its neighbors with it.
- Frame too small by 8 for each pair of values and all else equal, in GX and elsewhere: the two parts of a product or a sum in locals of their own,
  `columns = ...; rows = ...; size = columns * rows;`, or one u8 local for a converted float. By 0x30 with three equal blocks: the block is a
  `static inline` helper with two locals, called three times (fn_80035C48, 14 words down to 0).
- Frame 12 too small in a sum of single bits: a counted loop that the compiler unrolled whole, `for (i = 1; i < 9; i++) size += low >> i & 1`.
- `mr` too many before `rlwimi` in `word = 0; SetBits(...); SetBits(...)`: the first two fields in one expression, `word = a | b << 9;`, and only then
  the number (fn_800355B4). One wrong register around the write of a command: the last field set inside the argument,
  `SendBp(word = (word & 0xFFFFFF) | n << 24)` (fn_80033838).
- Two halves of a register's value used far apart, 26 words of registers: both halves in locals at once instead of the word (GXSendTexSize).
- Several commands made and sent in a loop: first all SetBits, then all sends (fn_80035730, 34 words down to 21).
- The C library (Sdk/Printf, CString, Math*): `-inline auto,deferred -bool off -str reuse,pool,readonly`. All strings of a file reached from one
  `lis; addi` at odd places in .rodata are `-str reuse,pool,readonly`; their order reversed means `-inline deferred`.
- `cmplwi` against a letter where ours has `cmpwi`: C's character constants are ints, so name the letters in an `enum` (Format). `lbzu; extsb`
  right behind the load: the variable for the character is an `int`. `c ? '0' : ' '` is `int('0')`.
- Two registers swapped through a whole loop with a cursor: copy the parameter into the local that the helper then moves on,
  `at = format; ... at = Parse(at, ...)`, instead of parsing from the other variable (Format, 39 words down to 0).
- `__mod2u`/`__div2u` with 64 bits: write the operators for CodeWarrior and the calls for clang (MODULO, DIVIDE in Sdk/Printf.cpp).
- A product that is not joined with its sum (`fmuls; fsubs`) is a variable of its own. `if (x)` puts x first in `fcmpu`, `x != 0.0f` the constant.
- Tables reached through one address kept in a register: they are defined in this file, not `extern` (powf, 200 words).
- `add; addi -1` for a roundup: `(step - 1 + x) / step`; `(step + x - 1)` puts the `addi` first. `add rX,offset,base; lbzx`: an unsigned
  index, `values[u32(code + offset)]` (fn_80054500, 103 words down to 0).
- THP's rows (80055F60, 80057970): a decrement in r4 instead of r3 is the same local that held the column, `left = x; left--; x = left;`, and the
  address of the lines in r3 comes through `static inline void Into(u8* plane, u32 width)`: 8 words down to 2, `slwi r3` stays.
- Inline assembly with `ps_madd` and a C++ version for the test runs: `"-ffp-contract=on"` in the flags, or the results differ in the last bit and in
  the sign of 0 (THPDecoder).
- 0x30303030 behind a `blr` up to the next 32 bytes is filling, not a function: take such rows out of functions.tsv (80055D9C, 80057968).
- The disc and video libraries (Sdk/DVD*, Sdk/VI): `-inline auto -bool off -char unsigned`. `lbz; cmplwi` on text without `extsb` is the sign of it.
- A 64-bit global whose halves are loaded in the other order, or stored back in the other order, is `volatile s64`/`volatile u64` (gDvdResetTime, gViChanged).
- `subf. r0; ble; subf r5; li 0; divw`: a MIN/MAX macro that works out its argument twice, against `0L`. With a plain `0` ours keeps the
  first result. A global used in several of those goes into a local first, `move = gViMoveY;` (Fit in Sdk/VI, 180 words down to 17).
- 8 bytes of frame too many from `x = cond ? 2 : 1;`: `if (cond) x = 2; else x = 1;` (Fit).
- A `switch` whose cases only `return` is expanded in its callers by `-inline auto`; with `return x; break;` it stays a call (ViTimingOf).
- Most of a long function in other registers, all sums right: the order of the u16 locals at its top. Trying orders by script took ViSetLines
  from 73 words to 7. `x / 16 * 32` as one `rlwinm` needs an unsigned x (ViSetBuffers).
- A function that calls itself and is expanded into itself too often: `at += Copy(...); return at;` instead of `return at + Copy(...)` (DVDEntryToPath).
- `lwz; addi; cmplwi` for `x == a || x == a + 1` only comes from a local or a field that is not volatile: read a volatile one into a local first (DVDCancel).
- A name in config/names that a second file gives to another address takes the name away from the first one, and check.py then says WRONG for
  code that was right (`gFiles` in System/File and in the C library): grep config/names before naming a global.
- Paired-single `asm` expanded into C (Sdk/THPCosine): floats named f0 to f13 in it make the constants kept in f27 to f31 come out rotated
  by one; `register f32` variables for all of them, declared after the constants and the lowest register last, took 1,650 words to 115.
- Constants kept for a whole loop: `register f32 c = 1.0f;` locals of the inline function, in the order of f27 to f31.
- The locals of an inline function with `asm` take registers in reverse, the last one the lowest. How many `register` variables it has moves
  registers elsewhere in the caller: merge two whose uses don't overlap, or split one.
- An address taken in C (`x = table;`) gets its register before all the locals; set in the asm (`lis t, sym@ha; addi x, t, sym@l`) it takes its
  place among them (THPReadBlockY). `andi.` for `x & 15` means the code around it is asm too, C gives `clrlwi.`.
- One `lis` for several static arrays where the game has one each: the file has other .bss of its own, split the function off (Sdk/THPInit).
- "constants the game does not load" beside a few differing words is a wrong value, not noise: look at the game's float (1.847759f, one step
  below 1.84775907f, in Sdk/THPCosine).
- A constructor that a file emits out of line is only graded with a second line in config/names, `7FCF59C4 NewAi::__ct`.
- Globals that a test needs to point at a builder's data: fixed free addresses in the .json's `globals`, filled by the builder (THPMacroblocks);
  an array of pointers is one big number. What a builder writes to a global itself is overwritten afterwards.
- The C++ runtime's own files (Sdk/Exceptions, DynamicCast, ThrowException): `-Cpp_exceptions on -RTTI on` and `-inline auto,deferred`; strings apart
  from the switch tables are `-str reuse,readonly` without `pool`. Destructors with a `throw()` give the specification blocks. A bare
  `#pragma exception_magic` before a `try` makes `__exception_magic` the catch block's own information.
- A frame 8 or 16 bytes too small with all instructions right: every named local counts there, also one that stays in a register. Name the parts of
  an expression, `const u32 used = a - b;`, or let a small inline helper return a named local (Sdk/FileWrite, fn_80050394 in Sdk/Alloc).
- `clrlwi. r0,r6; mr r3,r0` for a count and `add r6,r3,r5` straight into its register: `out = to; out += size; count = out & 3; if (count)` in
  steps. `clrlwi. r6,r0` without the `mr`: the assignment in the condition (Sdk/MemoryCopy).
- `add r0,r9,r5; mr r4,r0` for each step of an unrolled loop: `char* const next = at + step;` first, `at = next` last (fn_80050260).
- A flag tested and nothing done for it: the call of an inline function that is empty here (fn_80050C28).
- A field compared from r5 and kept there, where ours loads r0 and copies it: `n = p->mDigits > 36 ? 36 : p->mDigits` (fn_80050874).
- One word that differs although both sides of the listing read the same, on a branch: the hint bit. An asm function needs the `+` written out (fn_8004FB70).
- `u8 a : 3` right after a run of `u32` bit-fields: clang packs it into the run's free bits, the game's compiler starts a new byte. Fill the run up
  (`u32 : 19;`) and check the offset of the field after it; match.py can't see this, only the test runs do (CFile).
- Only two saved registers swapped, or the operands of one multiplication: move the block they are in to a small inline function with parameters, its
  locals in the order of the loads. Five functions of the C library's memory and the exceptions matched that way (fn_800506CC, fn_8004FE78,
  fn_8004E2D8, fn_8004E974: `size` before `count`, `one += size * count`).
- `addi r3,r5,0; subf r4,r5,r4` for `f(start, end - start)` where ours has `start` in r3 at once: pass the array itself, the locals only for the
  subtractions (fn_8004FFA4).
- Two volatile reads of different addresses come out in the other order than written: the compiler swaps them, so write the one the game reads
  second first (ReadPlace in Sdk/VI).
- `frsqrte`, the steps and a compare with 0 around a sum of squares, registers off: `SquareRoot(x * x + y * y + z * z)` of Engine/Vec.hpp with
  the sum as the argument, the scaled values assigned to locals before it (fn_80034190 in Sdk/GXLight).
- A bool or an index that differs only in the test runs: look at the bytes of the made-up object first. A byte that can name any of 32 entries
  needs a builder with all 32 (Engine/TileTerrain.py).
- The thunks behind the table of a craft's weapons (`addi r3,r3,-224; b X`, 8 bytes; with a virtual base 20 bytes): the compiler makes them
  itself, last method first, for a class with two bases that have tables (`struct Vader : Front, Weapons`). Tried: word for word the same, but their
  names are `@224@Slot__5VaderFi`, which config/names and match.py can't hold. Leave the written-out functions; nothing in the source helps.
- A loop over records of changing size with the pointer, the counter and a flag in rotated registers: keep the place as `const u8* at`, declared last,
  with the record as a local of the loop's body, `const T* const x = reinterpret_cast<const T*>(at);`, and one step `at += 8 + bytes;`; the other
  locals above it, their values assigned after (WireFrameDrawPolygons).
- `fcmpu` of a difference with a constant that has a register of its own: `f32 change = 0.0f; if ((change = a - b) != 0.0f)` (fn_7FCCD32C in Game/Hud).
- `cmpw r3,rN` with a call's result on the left: a small inline that gets the other value as a parameter and keeps the result in a const local
  (`IsAtHome` in CraftSelectFindPlace). `or.` where ours has `mr` and `cmplwi`: assign and cast within the condition, the pointer in its final type.
- Only the bounds of a double loop in rotated registers: declare every bound and counter at the top and assign them later (fn_7FCC1B8C in
  Engine/HeightTerrain).
- Three frames too small by the same 0x88 bytes, everything else right, are the three users of one inline function (SetPanel in Game/Hud): something
  in it has room without code. Plain unused locals, a dead branch, and helpers around its vector calls don't give it.
- `addi` of several stack addresses before a loop, in another order or in other registers: pointer locals declared in the order of the registers
  and assigned in the order of the `addi` (`Vec3 *start, *end, *out; out = &way; end = &to; start = &from;`, ClusterSplit in Game/Rocket).
- Only the operands of an `fmuls` by a constant swapped: put the constant in the variable first, `way = kStep; way = letter * way;`, and give the
  second factor its own local (fn_7FD7B938 in Game/LetterRing).
- Frame 8 too small in a function that only passes its parameters on through a table: look at the types. Two neighboring `u8`/`bool` parameters are
  narrowed on the stack where `s32` ones aren't (YWingWeaponsDrawAt; its table's pass and turret are a `u8` and a `bool`).
- A helper that is inlined in one part of a long function but whose registers are off: write that one use out with a local of the function
  (the first `reg` of fn_8003C910 in Sdk/VI: 32 words to 24).
- Our compiler inlines a call that the game makes: don't `skip` the function in check.py. `[[clang::noinline]]` for clang on the callee makes both
  sides call it, so that it's tested (HomingClusterRelease in Game/Rocket).
- A stack struct or matrix 4 bytes too low with the unused result of a call: `const bool found = p->mTable->Find(p, &x); return found;` in a
  small inline function (RaysAddObject, RaysMoveObject). Bools from calls count, plain `if (F())` doesn't. More slots of 4 bytes, the code
  the same: one getter used at every place that reads a small field (`HitBone(item)`, returning u32, not u16; RayModel, 117 words to 0).
- The matrix 4 too low and the variable above it right: one local less (`u32(screen - 22) <= 5` in place) and one getter more (FrontEndPageDraw).
- `lfs f5; fsubs f5,f6,f5` where ours takes f1 for the difference and f5 for what it is compared with: the subtraction is an inline
  function of two floats, `Beyond(VecDot(a, b), distance)` (CameraSeesSphere).
- Two saved registers for one object in `x->Set(x->Get() / x->Part())`, frame 8 smaller: the global getter written out three times,
  `gCraftManager.GetCraft()->...`, no local (OrdersUpdate, 116 words to 25; clang evaluates the two calls in the other order).
- `li rI,0; mulli r0,rI,size` with `clrlwi r0,rI,24; cmplwi` at the end of the loop: `for (int i = 0; u8(i) < N; i++)`, the whole loop
  in a small inline function (GlowFilesFree). A frame 8 too small around `sprite.mFlags |= x`, done in the loop and after it: one
  inline function for both places; one place alone changes nothing (GlowFilesLoad).
- The memory of `new` in the register of a dead parameter: a real `new T(...)`, its constructor only declared, in a one-line inline
  function that returns it. Two saved registers swapped in an expanded helper with a flag: declare the pointer, then the flag,
  and set the pointer after it (ResourceInit).
- `addi r3,r3,-0xE0; b F` can't come from a written function: the compiler makes these for a class whose second base has virtual
  functions that the class replaces, last one of the table first, when the class's first virtual function is defined in the file.
  They are named `@224@Name__5ClassFv`, which match.py and config/names don't accept yet.
- A function that is both expanded in its file and there by itself (TextBox::TextBox): `inline` leaves the copy out, without it
  a constructor called by `new` isn't expanded, also not with `-inline auto`. No way found.
- Operands of `fadds` swapped and constants in other registers around rectangles drawn from numbers (`y - 2.0f + 14.0f`): the constants were
  plain, not `const`, locals, `f32 x = -167.5f, width = 175.0f, height = 14.0f;`, and each corner is worked out from them; how many of them
  there are shows in the frame (FrontEndDrawBar). Two constant arguments of one helper named the same way: frame 8 bigger (LeadersSetup).
- `li r0,0; stb` for a flag and a `li r28,0` of its own for a later loop's counter, ours shares one zero: the loop is written out in the
  function, not in an inline helper (ObjDs2CoreTowerInit).
- A byte that is compared raw against a getter's result, in another register: the getter returns `const u8&` (SoundSettingsInput), and one
  for an `s8` returns `long` (SpecialFeaturesInput).
- A float packed into a register's bits: all words declared together first, the bits read once, `bits << 9 >> 21`, `(bits & 0x7F800000) >> 12`,
  `bits >> 31 << 19`, in the order that the instructions show, not the hardware's (fn_80036CC0).
- A frame 8 too small, and a parameter whose address is taken sits too high in it: every parameter has a place there, in the order of
  the declaration, so the offset gives the real order. The functions that rays test the ground with are (from, way, length, what, hit,
  radius) as RocksTrace is, not (from, way, what, hit, length, radius) as GroundRay and GroundSphereRay say (DecorationsHitBall, which
  also has `Root(tree)`, an inline getter; TunnelHitBall looks the same). A parameter that a function never reads counts too
  (SpringForceX18).
- A local array 4 too low in a frame of the right size: a call wrapped in a small inline that takes the whole action, not one of its
  fields, `FindTarget(targets, action, context)` (ScriptWalkPath).
- The result of a call copied twice, `mr r0,r3; mr r23,r0`: the next call sits in an inline helper of its own, `IsValid(seq)`
  (MusicTrackPlay; 13 words left).
- CraftWeaponsLoad and CraftWeaponsReset match with `(CraftHealth* weapons, u32 slot, u8 link)`, as their table has it; their
  declaration and the callers in all `*Weapons.cpp` lack the last two, which are handed on and never read.
- Test data for a function that walks the level and loads models: `@shape('Level')` with a few level objects, and packages written into
  gModels at its own address (Decorations.py: 4% became 82%).
- A constructor that check.py calls untested, `_ZN6TunnelC2Ev  'NoneType' object is not subscriptable`: `[[clang::always_inline]]` on it for
  clang only, its plain class name in config/names, and `"expanded": ["_ZN6TunnelC2Ev"]` in the .json (Tunnel, TextBox).
- __sinit copies one 12-byte zero struct to the stack once and uses it for every empty entry of a table: null pointers to member functions. Write
  the table as the real thing, `void (FrontEndScreens::*table[])()` with `0` for the empty ones, for this compiler only (FrontEndParts, 1876 bytes).
- __sinit fills the tables of several derived classes, each with its own `lis; addi` and in reverse order, and their small functions come after
  it: those are virtual functions defined inside the classes, not written behind them (ObjPilot).
- A hand-written initializer of a global with constructors and destructors differs in its first words: let the compiler make it, `"sinit"` in the
  .json, and keep the written-out functions for clang only (HangarPilot).
- A frame 16 too small in a condition that tests one field three times: read it into a local first, the later tests through a small getter with
  a local of its own (CraftFree).
- `next` and what the loop before kept in swapped registers in a walk over a list: `b->mNext` through a getter, `NextOf(b)`, everywhere (fn_800268C4).
- Stores to local arrays that the scheduler mixes, where the game keeps their order up to one point: a store through a pointer that was set before
  an earlier call ends what it may move there (fn_7FD76A34: 67 words became 4, but no natural code for it found).
- `li rA,0; slwi rB,rA,3` before a loop over the entries (one zero made from the other): `for (i = count = 0; ...)` with `s32 i, count`
  (AnimSetsClear).
- Size or pointer of a vector read 4 to 8 bytes of frame too few: `Data(v)` with a local pointer that is returned, `Size(v)` with a local
  count (LargeVectorCopy; VoxUpdate needed the same for a count and a float: `const f32 since = vox->mSince; return since;`).
- Two registers swapped around a masked index in a helper: the masked index is a `const u16` local there (WObjectAddKind).
- A constant loop that keeps its start test and shares its 0 with a call's argument: one `s32 i` for all the loops, the bound `long(kNum)`
  instead of the unsigned enum (ObjectsOpen).
- A stack array 4 bytes too high or low: move the index of the inner loop across it in the declarations (ReadQuantizers).
- `add r25,r0,r25` where `add r25,r25,r0` comes: one sum, the base first (`base + size + offset`), instead of `lo = ...; lo += base` (VMSetup).
- One `addi r3,r13,x` for a store and the return, after a store to `x(r13)` itself: `(file = &gFile)->mFirst = a; file->mSecond = b; return
  file;`. And `lbz r4; addic. r6,r4,-1` with a count down: `i = (count = gList.mCount) - 1` with `u32 count` (SoundFindStream).
- Arguments of the next call computed before a plain store of a constant: the store through a setter on the inner object that a getter
  returns, `SetMethod(cloth->GetSystem(), kind)`; the same setter on the outer object changes nothing (ObjBalloonClothMake).
- A long function whose shots, copies or loops repeat, written with macros, and a frame hundreds of bytes too small: write each block out as
  its sibling does, with the getters for the craft's data, cockpit and id. Then toggle single getters by script until the last words fit:
  388 words became 0 (AWingFire, after XWingFire).
- A loop to 2 kept whole, with `cmplwi rN,2` and no `clrlwi` or jump to a test at the end: its counter is `u32`, though the loops next to
  it have `u8` ones (AWingFire).
- A float polynomial whose steps differ only by registers: put the coefficients into the steps (no names for them) and each product into the
  one variable, `cubic = t * (6.0f * cubic + square)`; the same variable for the curve, its slope and its bend (SplinePoint, SplinePlaceAt).
- Two array elements loaded in the other order for `f(a[i], a[i + 1])` when the helper needs their difference: pass that, `f(a[i], a[i + 1] - a[i])`.
- `-near / d` and `-(far * near) / d` with swapped registers: a getter for the whole difference, `Depth(camera)` (CameraProjection).
- `lfs f2,0; fmr; fmr` in front of a loop over a float: `f32 start = 0.0f;` first, `for (f32 time = start; ...)`, and the quotient written right
  in the clamp's arguments (CraftTurnBackHeight).
- An integer argument loaded before the float one in front of it, all else equal: the float comes first in the prototype; the registers
  don't tell (BombInit). And `r = a + b` after `if (d < a + b)` is computed once but gets the registers of two expressions (BombUpdate).
- `add rN,base,i*4; addi rN,rN,offset` where `&g.mArray[i]` gives them in the other order: an index that runs past the array into the fields
  behind it, `reinterpret_cast<u32*>(&g.mArray) + i` (TrkAccessSpecial).
- `li rN,640; cmpwi rN,16` for a constant, not folded: `s32 width = 640;` compared with a `long` constant, `width < 16L` (fn_7FD32D2C; its
  frame still lacks 16 bytes).
- "0 runs, stand-in: huge allocation": a size that comes from a call that is only logged. A list for the plain type gives such calls sensible
  results, `"types": {"unsigned int": [0, 1, 65535, 337920]}` (HangarOpen, 0% to 100%).
- "untested" for a function that makes its objects with `new`: what MemNew returns is one of `w.objects['void']`, so a builder can put a finished
  object there four times; and `calls` must be above what the logged run makes (VaderCapeOpen, 0% to 100%).
- Addresses that must not be aligned (a target to copy to): the same list, filled by the builder of a global's struct (System/File.py).
- The test runs take `frsqrte` and `fres` as exact, so a square root written with the steps that refine the guess passes for one without them, and
  the other way round. Count `frsqrte`, `fres` and `fdivs` on both sides of a function that can't match (FrustumSeesMesh: the guess, then its
  `fres`, `ROUGH_INVERSE(FRootEstimate(sq))`, and no steps).
