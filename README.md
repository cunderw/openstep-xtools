# openstep-xtools

A cross toolchain for OPENSTEP 4.2 (Intel). Compile modern C (C99 and later) with the Mac's clang.
Assemble and link in the OPENSTEP guest.

OPENSTEP's own compiler is gcc 2.7.2.1 (C89). It cannot compile modern C code, for example QuickJS.
This toolchain uses clang for compilation and the guest's assembler and linker.

## Sibling repositories

| Repository | Content |
|---|---|
| [openstep-qemu-env](https://github.com/cunderw/openstep-qemu-env) | QEMU start scripts and the `guest` control script. This toolchain needs `guest`. |
| [openstep-xtools](https://github.com/cunderw/openstep-xtools) | This repository. |
| [openstep-claude](https://github.com/cunderw/openstep-claude) | Claude Code on OPENSTEP. It uses this toolchain. |
| [openstep-dotfiles](https://github.com/cunderw/openstep-dotfiles) | bash setup and a cron job runner for the guest. |

## Requirements

- A Mac with Xcode command line tools (`clang`, `python3`, `perl`, `curl`).
- An OPENSTEP 4.2 guest with Developer Tools installed, controlled by `guest` from openstep-qemu-env.

## Setup

```sh
git clone https://github.com/cunderw/openstep-qemu-env
git clone https://github.com/cunderw/openstep-xtools
cd openstep-xtools
./fetch-musl.sh       # musl 1.2.5 into third_party/
./fetch-sysroot.sh    # headers and symbol lists from your running guest into sysroot/
```

This repository does not contain the OPENSTEP headers. They are NeXT/Apple property.
`fetch-sysroot.sh` copies them from your own guest. It does these steps:

1. It packs `/usr/include` and `/NextDeveloper/Headers` in the guest and copies them to `sysroot/`.
2. It replaces each `#include ARCH_INCLUDE(prefix/, file.h)` with `#include <prefix/i386/file.h>`. clang cannot expand that macro in an include.
3. It writes `sys.nm`, `libm.nm` and `libcc.nm` (`nm` of the System framework, `libm.a` and `libcc.a`).
   Use them to find which C library functions the guest has.

## Tools

| Tool | Function |
|---|---|
| `bin/nxcc` | clang for `i386-apple-darwin8`, Pentium, no SSE, with the guest headers and `nxcompat/include`. |
| `bin/nxfix.py IN.s OUT.s` | Converts clang assembly to the OPENSTEP assembler dialect. |
| `bin/nxbuild NAME [CFLAGS] -- FILES` | Compiles on the Mac, copies the assembly to the guest, assembles and links there. `.s` inputs go through unchanged. |
| `bin/mkcompat` | Builds `build/nxcompat/*.s`: nxcompat plus a musl libm subset. Add these files to every link. |
| `bin/nxcc-musl` | `nxcc` with musl's headers, for the libm sources. |
| `bin/nxcc-nobuiltin` | `nxcc -fno-builtin`. |

## Settings

| Variable | Default | Used by |
|---|---|---|
| `NXGUEST` | `nxbuild`: `../guest`, else `../openstep-qemu-env/guest`. `fetch-sysroot.sh`: `../openstep-qemu-env/guest` | `nxbuild`, `fetch-sysroot.sh` |
| `NXSYSROOT` | `sysroot` in this repository | `nxcc`, `fetch-sysroot.sh` |
| `NXMUSL` | `third_party/musl-1.2.5` | `nxcc-musl`, `mkcompat` |
| `NXBUILD_DIR` | `build` in this repository | `nxbuild`, `mkcompat` |
| `NXGUEST_DIR` | `/me/build` | `nxbuild` (build directory in the guest) |
| `NXJOBS` | 8 | `nxbuild` (parallel compiles) |
| `NXLIBS` | `-lm` | `nxbuild` (link libraries) |
| `GUEST_TIMEOUT` | 1800 | `nxbuild` (guest command time limit, seconds) |

## Example

```sh
bin/mkcompat
bin/nxbuild hello -O2 -- tests/hello.c build/nxcompat/*.s
../openstep-qemu-env/guest /me/build/hello/hello
```

Expected output: `c99 ok 2 2 2565527131477 1.5`.

## Assembler differences

`nxfix.py` handles these differences. Each one caused a wrong program, not an error.

- Code alignment: the old assembler pads with zero bytes. Code that falls through the padding runs them. Text alignment uses `0x90`.
- Symbol assignments (`X = A-B`, jump tables) resolve too early. The fixer puts the expression at each use.
- `fildll`/`fistpll` assemble as 32-bit operations. The 64-bit names are `fildq`/`fistpq`.
- Calls to functions outside the file go through NeXT PIC stubs (`.picsymbol_stub`, `.lazy_symbol_pointer`).
- libgcc helpers have one underscore less (`___divdi3` becomes `__divdi3`, from `/lib/libcc.a`).
- Lines longer than about 200 characters fail. The fixer splits data lines.

## Notes

- Compile `nxcompat.c` with `-fno-builtin`. Without it, clang turns `memset` inside `__bzero` into a call to `__bzero`.
- musl compiles with `-ffp-eval-method=source`. OPENSTEP runs the x87 FPU at 53-bit precision.
  musl's i386 default (80-bit evaluation) made `floor`, `ceil` and `sin` return wrong values.
- The old assembler cannot assemble `cmov`. Keep `-march=pentium`.

## Third-party code

| Path | Origin | Licence |
|---|---|---|
| `third_party/stb/deprecated/stb_sprintf.h` | [nothings/stb](https://github.com/nothings/stb) commit `6b5799b`, stb_sprintf v1.10 | MIT or public domain (text in the file) |
| `third_party/musl-1.2.5/` (fetched, not in git) | [musl](https://musl.libc.org) 1.2.5 | MIT |

## Licence

MIT. See `LICENSE`. Third-party files keep their own licences.
