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
| [openstep-clipsync](https://github.com/cunderw/openstep-clipsync) | Clipboard sync between the Mac and the guest. |
| [openstep-dev](https://github.com/cunderw/openstep-dev) | The umbrella repository. It contains all the parts as submodules. |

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
| `bin/nxcross` | Cross builds of configure-and-make C packages. See "Cross builds of packages". |
| `bin/nxcc-driver` | A `cc` for make on the Mac. It compiles with `nxcc` and `nxfix.py`. Used by `nxcross`. |
| `bin/nxar` | An `ar` for make on the Mac. It writes a placeholder archive. Used by `nxcross`. |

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
| `GUEST_TIMEOUT` | 1800 (`nxcross`: 3600) | `nxbuild`, `nxcross` (guest command time limit, seconds) |
| `NXCC_NOCOMPAT` | 0 | `nxcc`: 1 leaves out `nxcompat/include` |
| `OPENSTEP_VM` | none | `guest`: the build VM that `nxcross` and `nxbuild` use |
| `NXCROSS_COMPAT` | 0 | `nxcc-driver`, `nxcross`: 1 compiles with nxcompat and links all of `build/nxcompat` |
| `NXCROSS_CFLAGS` | none | `nxcc-driver`: more flags for each compile |

## Example

```sh
bin/mkcompat
bin/nxbuild hello -O2 -- tests/hello.c build/nxcompat/*.s
../openstep-qemu-env/guest /me/build/hello/hello
```

Expected output: `c99 ok 2 2 2565527131477 1.5`.

## Cross builds of packages

`nxcross` builds a package that uses `configure` and `make`. It splits the work:

1. `configure` runs in the guest, with the guest `cc` (gcc 2.7.2). Its tests compile and run programs, so they must run there.
2. `make` runs on the Mac. `nxcc-driver` compiles each C file to OPENSTEP assembly. The `.o` file holds this assembly.
3. `nxcross ship` sends the new files to the guest in one tar. The guest assembles each `.o` file.
   Then the guest `gnumake` runs in the configured tree. All objects are new, so it only links, archives and installs.

In the guest, `CC` is a guard script (`.nxcross/cc`). It links and adds the run-time helpers (`nxcompat/src/nxrt.c`).
It stops the build if the guest make tries to compile a file. It replaces `x.c` with the cross-built `x.o` in a link.

### Procedure

Use a build VM, not your own VM. Set `OPENSTEP_VM` to its name, and `NXGUEST` to the `guest` script.

1. Configure the package in the guest, as its openstep-pkg recipe does. Example (gawk):

   ```sh
   cd /me/xb && gzip -dc gawk-3.1.8.tar.gz | tar xf - && cd gawk-3.1.8
   patch -p1 < /usr/local/openstep-pkg/gawk/gawk-3.1.8-openstep.patch
   ac_cv_func_working_mktime=yes CONFIG_SHELL=/usr/local/bin/ksh \
     /usr/local/bin/ksh ./configure --disable-nls --prefix=/usr/local
   ```

2. On the Mac, copy the configured tree, then build:

   ```sh
   bin/nxcross pull /me/xb/gawk-3.1.8 build/xb      # makes build/xb/gawk-3.1.8
   cd build/xb/gawk-3.1.8
   ../../../bin/nxcross make -j8                    # compiles on the Mac
   ../../../bin/nxcross ship                        # assembles and links in the guest
   ```

3. Run the tests in the guest. Set `CC` to the guard, so that a test cannot compile with the guest `cc`:

   ```sh
   cd /me/xb/gawk-3.1.8/test && gnumake -k check CC=/me/xb/gawk-3.1.8/.nxcross/cc
   ```

   A long test run needs the cron runner (see the guest README). In gawk, `noloop1` does not stop in the
   emulated guest; the pilot used a watchdog that stops a test after 90 s of CPU time.

After a change on the Mac, run `nxcross make` and `nxcross ship` again. `ship` sends only the files that changed after the last ship.
Give `ship` make arguments to pass them to the guest `gnumake`, for example `nxcross ship install DESTDIR=/tmp/root`.
The guest logs are `.nxcross/as.log` (assembler) and `.nxcross/make.log` in the guest tree.
`ship` stops before the make if the assembler writes any message. It lists the other files that it sends.

### Compiler settings

`configure` tested the guest compiler and the guest headers. `nxcc-driver` makes clang agree with them:

- It does not use `nxcompat/include`, and it does not define `_POSIX_SOURCE`.
  With `_POSIX_SOURCE`, the NeXT headers define `ssize_t` and `pid_t`, and `config.h` defines them again.
- It defines the guest `cc` macros: `__GNUC__` 2, `__GNUC_MINOR__` 7, `__GNU__`, `NX_COMPILER_RELEASE_*` and `NS_TARGET_*`.
  Packages select headers by compiler version. For example, gawk includes `<libc.h>` for a gcc older than 2.7.
- `-mlong-double-80`: `long double` has 12 bytes, as in gcc 2.7.2. The clang default has 16 bytes.
- `-fshort-wchar`: `wchar_t` is `unsigned short`, as in the NeXT headers. The clang default has 4-byte characters.
- `-fcommon`: tentative definitions merge, as in gcc 2.7.2.
- It changes the errors for implicit declarations, implicit `int` and pointer conversions to warnings.
- It removes `-g`. `nxfix.py` does not convert debug sections.

Set `NXCROSS_COMPAT=1` to compile with `nxcompat` instead (C99 printf family and other additions).
Then run `bin/mkcompat` first. `ship` links all of `build/nxcompat`. Use this mode only for a package whose configure
results do not conflict with `nxcompat`. The gawk pilot did not use this mode.

### Pilot: gawk 3.1.8

| Step | Native (guest gcc 2.7.2) | Cross (`nxcross`) |
|---|---|---|
| `configure` in the guest | 29 s | 29 s (the same step) |
| Copy the tree to the Mac | none | 11.7 s (`nxcross pull`, one time) |
| Compile and link | 14 s (`gnumake`) | 7.6 s: Mac `make -j8` 1.0 s, `ship` 6.6 s (guest step 3 s) |
| `gnumake -k check` | about 270 tests, 12 fail | the same 12 tests fail |

The 12 failures are the same in the two builds, and their outputs are byte-identical.
The two check logs are the same, except for numbers. The openstep-pkg test of gawk passes.
`noloop1` runs for more than 90 s in the emulated guest; a watchdog stopped it in the two runs.

A first cross build of gawk takes about 19 s (pull, make and ship). The native build takes 14 s.
Only a rebuild after a change is faster (about 8 s). gcc 2.7.2 is fast for small C89 packages.
A larger package can gain more, but the pilot did not measure one.
The main gain is that clang can compile C99 and newer code, which the guest `cc` cannot.

A second test (a library made with `ar` and a program that links it) gave the same output as the native build.
It checks `long double` (12 bytes), a struct with a `long double` member, `wchar_t` (2 bytes) and `wcstombs`.

### Limits

- Only C. The driver stops on C++, Objective-C and assembly sources.
- A build that runs a program that it built (a code generator) fails on the Mac.
  The Mac output of a link is a placeholder script that exits with status 1.
- `configure` must run in the guest. A package without a guest-runnable `configure` needs its own `config.h`.
- `ar t` and `ar x` do not work on the Mac (`nxar` writes placeholders).
- Function return values of more than 8 bytes: gcc 2.7.2 on NeXT passes the hidden result pointer in `%ebx`.
  clang passes it on the stack. clang code that calls such a function in a guest library gets a wrong result or a crash.
  A search of the `ansi/` and `bsd/` headers found no such function (`div` and `ldiv` return 8 bytes and work). Objective-C methods that return
  a struct (for example `NSRect`) have this problem.
- One `ship` must finish in `GUEST_TIMEOUT` (at most 3600 s). For a longer guest step, use the cron runner.
- libtool packages are not tested. libtool keeps its own `ar` and compiler settings from configure.
- `NXCROSS_COMPAT=1` and the dependency options (`-MD`, `-MF`) are not tested with a package.
- The guest `printf` does not know `%Lf`.
- The guest `tar` (in `pull`) can fail on path names of about 100 bytes or more. Keep the tree path short.

## Assembler differences

`nxfix.py` handles these differences. Each one caused a wrong program, not an error.

- Code alignment: the old assembler pads with zero bytes. Code that falls through the padding runs them. Text alignment uses `0x90`.
- Symbol assignments (`X = A-B`, jump tables) resolve too early. The fixer puts the expression at each use.
- `fildll`/`fistpll` assemble as 32-bit operations. The 64-bit names are `fildq`/`fistpq`.
- Calls to functions outside the file go through NeXT PIC stubs (`.picsymbol_stub`, `.lazy_symbol_pointer`).
- libgcc helpers have one underscore less (`___divdi3` becomes `__divdi3`, from `/lib/libcc.a`).
- Lines longer than about 200 characters fail. The fixer splits data lines.
- `.comm SYMBOL,SIZE,ALIGN`: the old assembler takes no alignment operand. The fixer removes it.

## Notes

- Compile `nxcompat.c` with `-fno-builtin`. Without it, clang turns `memset` inside `__bzero` into a call to `__bzero`.
- musl compiles with `-ffp-eval-method=source`. OPENSTEP runs the x87 FPU at 53-bit precision.
  musl's i386 default (80-bit evaluation) made `floor`, `ceil` and `sin` return wrong values.
- The old assembler cannot assemble `cmov`. Keep `-march=pentium`.
- `readdir`: the headers declare `struct dirent` with `d_off` first (the name at offset 12). The System framework's
  `readdir()` returns the 4.3BSD `struct direct` (the name at offset 8), so every name came back 4 bytes late.
  `nxcompat/include/dirent.h` sends `readdir` to `nx_readdir()` in `nxcompat.c`, which converts the entry.
- `remove`: OPENSTEP libc `remove()` only unlinks, and it fails on a directory. `nxcompat/include/stdio.h` sends
  `remove` to `nx_remove()`, which calls `rmdir()` for a directory and `unlink()` for anything else.
- `nxcompat/src/nxrt.c` holds `__bzero` and `memset_pattern16`. clang calls them on Darwin targets. `mkcompat` builds it with nxcompat.
- Tests: `python3 tests/test_nxfix.py` and `python3 tests/test_nxcc_driver.py` (the second one needs the sysroot).

## Third-party code

| Path | Origin | Licence |
|---|---|---|
| `third_party/stb/deprecated/stb_sprintf.h` | [nothings/stb](https://github.com/nothings/stb) commit `6b5799b`, stb_sprintf v1.10 | MIT or public domain (text in the file) |
| `third_party/musl-1.2.5/` (fetched, not in git) | [musl](https://musl.libc.org) 1.2.5 | MIT |

## Licence

MIT. See `LICENSE`. Third-party files keep their own licences.
