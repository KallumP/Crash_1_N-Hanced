# Coding Standards
## Where code goes
- `src/` - the original game's logic, ported from the PS1 game function by function (`gool.cpp`, `level.c`, `ns.c`, `cam.c` and so on). [Outline](outline.md) follows the game through these files.
- `src/formats/` - the layouts of the game's file entries
- `src/pc/` - everything the PS1 doesn't do for us, and Crash 1 N-Hanced's own features:
  - stand-ins for the PS1's hardware and libraries: `gfx/` for the GPU and GTE, `sound/` for the SPU, `pad.c` for the controller, `math.c` for the sine tables, `init.cpp` and `time.c`
  - Crash 1 N-Hanced's features, such as replays, settings and controls, the box HUD and the loading screen
- `src/ext/` - the in-game GUI, and the libraries it uses
- `src/launcher/` - the launcher

Some names appear in both `src/` and `src/pc/`. They aren't copies: the `src/` file is the original game's code, and it calls into the `src/pc/` one. For example, `src/pad.c` works out which buttons are tapped and held, and gets them from `SwPadRead` in `src/pc/pad.c`, which reads the keyboard.

`src/` and `src/pc/` were split this way so the shared code could build for both the PS1 and the PC, with `src/psx/` holding the PS1 side. The PS1 build has been removed (see [PS1 build](psx-build.md)), so the split is now between the original game and what Crash 1 N-Hanced adds. For a new feature, put its code in `src/pc/` and keep its changes to the original game's files to a call or a check, so they stay close to the original.

## Moving a file to C++
The code is moving to C++ a file at a time. A new file starts as C++, and a C file moves when a feature touches it:
- Finish the feature first, in whichever language its files are in.
- Once it works and its tests pass, try moving each C file it touched, each in its own commit.
- A file that's blocked (see below) stays C for now.

To move one:

1. Rename it from `.c` to `.cpp`, here and in each of the Makefile's source lists that has it: `SRC` (the game), `LAUNCHER_SRC` and `TEST_SRC`. The Makefile builds a `.cpp` with g++ and links it with the C.
2. Wrap in `extern "C"` each C header it calls, so its calls link to the C. Its own header needs the block only while a C file still calls into it; a header that only C++ files use has none. The block opens after the header's includes and closes before its include guard's `#endif`:
    ```
    #ifdef __cplusplus
    extern "C" {
    #endif
    ...
    #ifdef __cplusplus
    }
    #endif
    ```
3. Fix what g++ won't take, such as a field with its type's name (`process *process`), a `void *` used as another pointer without a cast, or designated initialisers out of order.
   - Cast pointers the C++ way (see [Types](#types)).
4. Take the `extern "C"` block off a header once every file that calls into it is C++: its own source, its callers, and its test in `tests/`. If a C caller was missed, the link fails and names it. A header one of the game's C files includes, such as a `src/pc/` file the launcher builds, keeps it while the game is C.

The game's headers read the same from C++ as from C:
- C embeds a struct with `-fplan9-extensions`: a member that's just a type, such as `colinfo;`. C++ has nothing like it.
- So an embedded struct's fields are in a `_FIELDS` macro, and `EMBED` puts them in: the type itself in C, an anonymous struct of the same fields in C++. `EMBED_UNION` does the same for a union.
- C can name an embedded struct by its type, as `frag->texinfo.colinfo`; C++ can't, so a C++ file uses the fields themselves.
- `min` and `max` are functions in C++, macros in C. C turns a bitfield into an `int`, but the function keeps its unsigned type, so a file moving to C++ writes `+` before a bitfield it passes: `min(+info.uv_idx, n)`.
- `swap` is `std::swap` in C++, and a macro in C.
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
3. After the struct it goes in, pin that struct's size and each embedded field's offset with `LAYOUT_SIZE` and `LAYOUT_AT`. They fail the build, in C and C++, if a field moves.
4. A bitfield can't be pinned that way, so its bits get a test in `tests/test_struct_bits.cpp`.

What still blocks a file is in a game header it includes:
- `pc/gfx/tex.h` names a parameter `delete`, so any file that includes it is blocked.
- `pc/gfx/pcgfx.h`'s `PRIM_NEXT` uses a `void *` as another pointer without a cast. It blocks a file that uses the macro, not one that only includes the header.
- `formats/gool.h`'s `gool_anim_header` is a macro that writes out a struct, which C++ won't take inside `sizeof`. It blocks a file that takes its size.
- `src/math.h` defines `sin`, `cos`, `atan2` and `sqrt` as macros, which break `<cmath>` when it's read after them. It blocks a file that includes it before a header that includes `<cmath>`.

A file that needs `src/math.h` can include it last, after every header that includes `<cmath>`, as `firstperson.cpp` does. Without it the file still compiles, with the standard library's `sin` and `cos` in place of the game's.

g++ finds `src/`'s headers with `-iquote`, so `#include "pc/boot_level.h"` works but `src/math.h` isn't taken for the system's `<math.h>`.

### Progress
| Part | Files | C++ | Still C | Done |
|---|---|---|---|---|
| Launcher (`src/launcher/`) | 44 | 15 | 29 | 34% |
| Game (`src/`, `src/pc/`, `src/ext/gui.cpp`) | 102 | 30 | 72 | 29% |

### What's left to move
"As is" means g++ takes the file unchanged; "small fixes" means fixes in the file itself; "blocked" means a game header it includes needs fixing first.

| Part | Still C | As is | Small fixes | Blocked |
|---|---|---|---|---|
| Launcher (`src/launcher/`) | 29 | 21 | 8 | 0 |
| Game (`src/`, `src/pc/`, `src/ext/gui.cpp`) | 72 | 50 | 11 | 11 |

### Tests to move
The tests in `tests/` move the same way. A test file has to be C++ before the `extern "C"` blocks come off the headers it tests.

| Files | C++ | Still C | Done | As is | Small fixes | Blocked |
|---|---|---|---|---|---|---|
| 125 | 33 | 92 | 26% | 84 | 5 | 3 |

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
- in C++, a cast between number types (integers, `char`, `bool`, floating point and enums) may be C-style: `(double)vol`. Between those it can only convert the number.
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
- screen proj (global) - `int32_t screen_proj` (gfx.c)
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
