# Coding Standards
## Where code goes
- `src/` - the original game's logic, ported from the PS1 game function by function (`gool.cpp`, `level.cpp`, `ns.cpp`, `cam.cpp` and so on). [Outline](outline.md) follows the game through these files.
- `src/formats/` - the layouts of the game's file entries
- `src/pc/` - what runs the game on a PC, and Crash 1 N-Hanced's own features:
  - stand-ins for the PS1's hardware and libraries: `gfx/` for the GPU and GTE, `sound/` for the SPU, `pad.cpp` for the controller, `math.cpp` for the sine tables, `init.cpp` and `time.cpp`
  - Crash 1 N-Hanced's features, such as replays, settings and controls, the box HUD and the loading screen
- `src/ext/` - the in-game GUI, and the libraries it uses
- `src/launcher/` - the launcher

Some names appear in both `src/` and `src/pc/`. They aren't copies: the `src/` file is the original game's code, and it calls into the `src/pc/` one. For example, `src/pad.cpp` works out which buttons are tapped and held, and gets them from `SwPadRead` in `src/pc/pad.cpp`, which reads the keyboard.

For a new feature, put its code in `src/pc/` and keep its changes to the original game's files to a call or a check, so they stay close to the original.

## C++
Every source and test file is a `.cpp`, built with g++.

A new file goes in one of the Makefile's source lists:
- `SRC`, the game
- `LAUNCHER_SRC`, the launcher
- `TEST_SRC`, the tests. It finds the files in `tests/` itself, but each game file the tests use is listed by hand.

What to know when changing the code:
- An embedded struct's fields are in a `_FIELDS` macro, and `EMBED` puts them in, as an anonymous struct of the same fields. `EMBED_UNION` does the same for a union.
- An embedded struct can't be named by its type, so use the fields themselves. A `texinfo`'s colours and region are set with `TexinfoSetColinfo` and `TexinfoSetRgninfo`.
- When a function says it returns something but doesn't, g++ drops the code after it. The build stops on one (`-Werror=return-type`): make it `void`, or return something.
- `min` and `max` are functions that keep a bitfield's unsigned type, so write `+` before a bitfield to pass it as an `int`: `min(+info.uv_idx, n)`.
- `abs` has no version for unsigned numbers, so `abs` of a `uint32_t` doesn't compile. Cast the number to `int32_t` first.
- No field has its type's name, which C++ rejects: `entry_ptr`, `page_ptr`, `nsd_ptr` and `collision_box`; the rect types say `location` and `dimension`.

To embed a struct:
1. Put its fields in a macro, each line but the last ending in `\`, and make the type from it:
    ```
    #define bound_FIELDS \
      vec p1; \
      vec p2;
    typedef struct { bound_FIELDS } bound;
    ```
2. Embed it with `EMBED(bound);`. Inside another `_FIELDS` macro, use `EMBED_NESTED(bound);`, since a macro isn't expanded again inside its own expansion.
3. After the struct it goes in, pin that struct's size and each embedded field's offset with `LAYOUT_SIZE` and `LAYOUT_AT`. They fail the build if a field moves.
4. A bitfield can't be pinned that way, so its bits get a test in `tests/test_struct_bits.cpp`.

`src/math.h` defines `sin`, `cos`, `atan2` and `sqrt` as macros for the game's own, and `<cmath>` can't be read after them.

A file that needs the game's `sin` and `cos` includes `src/math.h` last, after every header that includes `<cmath>`, with a comment saying why, as `gfx.cpp` does.

A file that leaves `src/math.h` out still compiles, but gets the standard library's `sin` and `cos` in place of the game's.

g++ finds `src/`'s headers with `-iquote`, so `#include "pc/boot_level.h"` works but `src/math.h` isn't taken for the system's `<math.h>`.

## Formatting
- 2 space tab size
- no newlines before open brackets
    ```
    if (cond) {
      do something
    }
    ```
    instead of
    ```
    if (cond)
    {
      do something
    }
    ```
- no increase of nesting level at case statements

## Variables
- no abbreviations where a whole word is possible: `rotation`, not `rot`; `polygon`, not `poly`. This goes for functions, parameters and types too
- the original game's own names, such as `obj->rot` and the common names below, are still abbreviated. They are to be renamed too, but not yet: until then leave them, and write a new name beside them out (`view_rotation`)
- underscore to delimit multi-word names (`int the_var;` instead of `int theVar;` (camelCase))
- a fixed piece of text, such as a tooltip, is a `static const char` array, not a `#define`: `static const char boot_level_tooltip[] = "...";`

## Functions
- `UpperCamelCase` for function names

## Types
- use plain `int` for:
  - indices, offsets, counts, integral iterators, ids, booleans, error/success codes
- use `uint32_t`, `uint16_t`, `uint8_t` for all other unsigned types
- use `int32_t`, `int16_t`, `int8_t` for all other signed types
- use `void*` for pointer to polymorphic data with no base type
- a cast between number types (integers, `char`, `bool`, floating point and enums) may be C-style: `(double)vol`. Between those it can only convert the number.
- a cast to or from a pointer is a C++ cast, never a C-style one:
  - `static_cast` for a `void *` to another pointer;
  - `const_cast` to drop `const`;
  - `reinterpret_cast` to read memory as another type, or between a pointer and an integer.

  A C-style cast tries each of these until one compiles, so on a pointer it can quietly drop `const` or reinterpret memory. Check what's being cast, not just what it's cast to: `(int)x` on a pointer is a `reinterpret_cast`.

## Style
- minimize nesting level where possible.
  - use `if (cond) { return code; }` instead of
    ```
    if (!cond) {
      do something
    }
    return code;   
    ```

## Project specific
### Common names

#### Generic
- integral iterator - `int i, ii` or `int i, j, k`
- index - `int idx`
- count - `int count`
- result code - `int res`
- value pair - `int a,b`
- character or character iterator - `char [*]c`
- entry - `entry *entry` or `entry *en`
- page - `page *page` or `page *pg`
- page struct - `page_struct *ps`
- page table entry - `nsd_pte *pte`
- entry reference - `entry_ref *ref`
- header - `<entry_type>_header *header`
- gool object - `gool_object *obj`
- gool object child [iterator] - `gool_object *child`
- timestamp (ticks or frames) - `uint32_t timestamp`

#### Specific
- index - `int <name>_idx`
- count - `int <name>_count`
- entry - `entry *svtx,*tgeo,*wgeo,*slst,*zone,*exec`
- page struct (texture page) - `page_struct *tps`
- page struct (audio page) - `page_struct *aps`
- header (secondary) - `<entry_type>_header *<abbrev>_header`
- timestamp - `uint32_t <name>_stamp`

#### Graphics
- model polygon - `<entry_type>_polygon [*]poly`
- local vector (generic) - `vec<subtype> [*]v`
- local vector - `vec<subtype> [*]trans,[*]rot,[*]scale`
- local color - `rgb<subtype> [*][<name>_]color`
- local color pair - `rgb<subtype> c1,c2`
- local uv - `vec2<subtype> [*]uv`
- local vertex - `vec<subtype> *vert`
- local vertex (model coordinates) - `<entry_type>_vertex *vert`
  (amongst usages of the other more specific local vertex name variants)
- local vertex (world/unrotated view coordinates) - `vec<subtype> u_vert`
- local vertex ([rotated] view coordinates) - `vec<subtype> r_vert`
- local vertex (screen coordinates) - `vec<subtype> s_vert`
- local matrix (generic) - `mat<subtype> [*]m`
- local matrix - `mat<subtype> [*]m_<name>`
- global matrix - `mat<subtype> [*]mn_<name>`
- global matrix, scaled - `mat<subtype> [*]ms_<name>`
- graphics primitive buffer - `void **prims_tail`
- local graphics primitive - `<typename> *prim`
- screen proj (global) - `int32_t screen_proj` (gfx.cpp)
- screen proj (local) - `int32_t proj`
- sin/cos results - `int16_t [s,c][x,y,z]`
- point difference - `vec<subtype> delta`

#### Naming conventions
- current <full_name> - `<typename> cur_<name>`
- previous <full_name> - `<typename> prev_<name>`  (**or `<typename> <name>_prev`)

### Ordering

#### Locals
- important structs/struct pointers first
- ints last, incl. counting iterators and indices

#### Globals
- closest as possible to original implementation order
- separate into `.rdata`, `.data`, `.sdata`, `.bss`, and `.sbss` sections
- follow declaration with comment containing original memory address

#### Includes
- source specific header first
- then in the following order:
  1. `common.h`
  2. `ns.h`
  3. `geom.h`  
  4. `gfx.h`
  5. `gool.h`
  6. `level.h`
  7. `slst.h`
  8. `cam.h`
  9. `solid.h`
 10. `pbak.h`
 11. `audio.h`
 12. `midi.h`
 13. `title.h`

- then any other headers at root level
- then format headers (i.e. headers from /formats), in order of entry
- then target specific headers
- `math.h` after all of those, in a file whose other headers include `<cmath>` (see [C++](#c))
