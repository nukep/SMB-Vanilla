# Decisions

This document lists the rationale for decisions made for this port


## Registers, temporary variables, and the stack, are all abstracted away

The 6502 code operates using registers, temporary variables, and the stack.

Registers include:
- 8-bit: A X Y
- 1-bit (flags): N V Z C

Temporary variables include:
- Addresses `$00` to `$07` inclusive. These are essentially treated as general-purpose registers.
- Address `$08` (ObjectOffset)
  - This is loaded/restored by many subroutines, but explicit inclusion as a global varaible created too much noise in the code.
- Addresses `$EB` to `$EF` inclusive. These are used the Gfx drawing code.
- And several others

These are all converted to parameters and local variables.

This results in much more readable code, but it also means that some classes of glitches are impossible (or very impractical) to implement.

Glitches that buffer-overflow into the stack, or into temporary variables, are usually not implemented.
Some implementions for glitches that occur in casual gameplay do however exist, such as reading `$EF` in `Setup_Vine`.


## The memory layout for data is abstracted away

Global variables live in `struct SMB_vars`, and dynamic constants/lookups live in `struct SMB_consts`. Like any regular C struct, its exact layout is target-dependent.

SMB1 and SMB2J on the NES and FDS have a static memory layout. It maps each variable and lookup to a specific memory address.

This is fine for the era-appropriate hardware, but it has a lot of restrictions for a modern port:
- It's hard to extend or reason with
- It's even harder to create non-byte types (see below)

**Case 1: 16-bit values**

The original layout would split the low and high bytes for 16-bit values across different addresses.
These would be stored as big-endian, or even completely separated!

- Example of big-endian: FrictionAdder (`$0701` and `$0702` for hi and lo).
- Example of separated: Player_PageLoc (hi at `$6E`), Player_X_Position (lo at `$87`).

In order to access these 16-bit values without altering the memory layout, it would require verbose macros to
pack/unpack the individual bytes.

**Case 2: Struct-of-arrays to Array-of-structs (SoA -> AoS)**

Arrays such as Enemy_ID, Enemy_X_Position, etc. - all combine to be fields for a logical entity.
The value for `Enemy_ID[1]` corresponds with `Enemy_X_Position[1]`, and act as fields in a structure.
The closest construct to this in modern languages is Struct-of-arrays (SoA).

With some exceptions such as Zig or Odin, conventional languages favor array-of-structs (AoS).
To keep thing easy to work with in C, it's ideal to port over to AoS.
That is, have something like `Actors[1].id` or `Actors[1].x` (note: "Enemy" is renamed to "Actor").

For regression-testing the original playback, prerecorded NES RAM data is deseralized into the new layout, then compared.


## Some data is hard-coded, some data is not

The guiding philosophy is: If a basic level editor can make changes, they should be playable in this port. That is: level, text, CHRROM, and music data.
Note that this is currently not likely to work _right now_, because the port doesn't account for shifted-around addresses of arrays in the ROM. But it should work in theory once there's a system for it.

Another philosophy is: If the data is "sufficiently code-like", then it's brought in and treated as code.

Sometimes the line of "sufficiently code-like" is blurred. In those cases, the choice is to load the data from ROM.

What's hard-coded (not read from ROM):
- Constants, such as identifiers or how fast a goomba moves
- Trivially-calculatable lookups
  - `Bitmasks` at `$c68a`, which is just `1 << n`
  - `FirebarTblOffsets` at `$cd2e`, which is just `n * 9`, and used as an offset for an 11 x 9 2d lookup
- Lookups for tiles and metatiles
- (Most) lookups that are only used in one function. Exceptions are traditionally level-editable data.

An upshot to bringing in data this way, is we can eliminate edge-cases that we know can't happen with the given data.


## Many function signatures correspond to the 6502, others do not

For the most part, function signatures correspond to the 6502 code.
One parameter might be register "A", another is register "X", and so on.

Example: `InitBowser` shows that `actor` is register X, and that there are no return values.
Unlisted registers (such as `Y`) are either modified or unmodified by the function.

```c
// Signature: [X] -> []
void InitBowser(struct SMB_actor *actor) { ...
```

Sometimes we have to change these signatures for code clarity. Such cases:
- When a function always returns a constant, such as 0. The constant is moved to the caller.
- When a function always returns a parameter. The parameter is treated as a pass-thru, and is moved to the caller.
- When function parameters are equivalent to each other. These are merged.


## The Block Buffer pointer is decomposed into x/y metatile coordinates

Whenever you see `mt_x` and `mt_y` in the code, it usually refers to a decomposed metatile buffer pointer.

The original SMB accesses the metatile buffer (aka the Block Buffer) by building a 16-bit pointer at addresses `$06` and `$07`.

The pointer would point to an address ranging from `$0500 - $05CF` and `$05D0 - $069F` (not counting overflow bugs). The `$0500` portion would be used for even pages, and the `$05D0` portion for odd pages. Each page is 16 metatiles wide by 13 metatiles tall, so the entire buffer spans 32x13 metatiles (0x1A0 bytes).

This had to be refactored for a few reasons:
- To make the intent clearer
- To not hardcode the `$0500` origin calculated by `GetBlockBufferAddr`
- To bounds-check accessess to the buffer
- To cleanly reimplement out-of-bounds bugs with this buffer (they're common!)
- To not translate NES pointers at runtime
- To avoid pointer arithmetic
  - Example 1: `CheckTopOfBlock`: To calculate the above block, our port passes `mt_y - 1`. The original subtracts 16 from the pointer.
  - Example 2: `PutBlockMetatile` (inlined): To calculate the PPU address of the metatile, our port relies on `mt_x` to determine the page. In the original, the comparison `$06 < #$d0` is made to determine if the pointer is for an even or odd page.

As a bonus, `mt_x` is an area-wide coordinate, and not confined to the wrapping behavior of the buffer. The resolved buffer offset is the same as the original because the calculation takes `mt_x % 32` - but this can be changed. This should make it more amenable to enhancement ports.


## State machines are flattened, made explicit

The original game implements global state machines in integer variables such as
`OperMode`, `OperMode_Task`, and `ScreenRoutineTask`.
The game would advance the state machines by incrementing the values for these variables.

This port replaces increments of these variables with explicit assignments, to make searching for states possible.

This port also flattens the hierarchy formed by `OperMode` and `OperMode_Task`, to reveal the mutually-exclusive nature of these states.
`ScreenRoutineTask` is also flattened, because it often specializes based on the OperMode it's part of.

All three of those variables are combined into a single `enum SMB_task` value.


## Metatile enum values are different

SMB1 and SMB2J use different values for metatiles. e.g. `MT_COIN` is 0xC2 and SMB1, but 0xC3 in SMB2J.

This port exposes metatile kinds in the API as `enum SMB_metatile`, which includes all metatiles from both games.
It would not be robust to export different values in the headers based on which game is running (which is runtime info).


## Requires C11. Older standards not guaranteed.

To reduce the complexity of supporting too many variants of C, this project sticks with a modern C standard. C23 features are also used if available. The project may be transitioned to C23 in the future, but tons of embedded compilers and LTS distros don't support it yet.

There may be a desire to compile this for older targets, or with C89-era compilers.
Recognizing this, I recommend users interested in this to transpile the C code using a tool like [Cake](https://github.com/thradams/cake/). I haven't fully tested it, but it seems approachable.


## Defined wraparound for signed integers

The C standard does not define signed integer wraparound.
We tell the compiler to define it. In GCC and Clang, this is done with `-fwrapv`.

There are many signed integer variables in the game, and quirks may rely on the wraparound behavior.

This port relies on treating signed overflow as defined behavior.

Without a compiler flag, the in-C workaround would be to have macros or helpers do signed modulo arithmetic for us.
I believe that's unnecessarily complicated given that any modern C compiler supports defining the behavior. Older compilers likely don't exploit the undefined behavior.


## Sprite indices are divided by four

The original game referred to locations in the sprite table by multiple-of-4 offsets.
This is because the NES encodes each sprite with 4 bytes: X, Y, the pattern number, and the attributes (e.g. flip, draw-behind).
This is also an implementation detail of the NES.

To make the code easier to understand - and to remove a potential footgun - sprite indices are multiples-of-1.


## Relative variables are removed

The original code had variables like `Player_Rel_XPos`, `Enemy_Rel_XPos`, etc. These were calculated values relative to the screen, in order to facilitate drawing sprites, or doing quick comparisons.
These are removed, because they're both stateful and easily derivable. In some cases, they caused subtle quirks if the code neglects to recalculate these values. The port faithfully recreates these quirks when it affects behavior. For cosmetic-only quirks, like the floatey number's X position, this port will deviate (see differences.md for details).


## Level data is parsed ahead-of-time

The original game parses the area data incrementally as it's rendered to the screen. It's a very simple format, so it wasn't too bad.

This port decides to parse the original area data into new data structures that are more flexible to changes.
