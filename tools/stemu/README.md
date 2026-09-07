# tools/stemu — run the Sozobon toolchain without a TOS ROM

`stemu` is a minimal user-mode 68000 emulator that runs the Sozobon Atari ST toolchain
(`tools/sozobon/BIN/*.TTP`) directly on the host. It needs **no TOS ROM and no Hatari**:
the Atari OS calls the tools make are intercepted and implemented against the host
filesystem and stdio.

```bash
make -C tools/stemu
```

```bash
tools/stemu/build.sh
```

The second command is the ROM-free counterpart of `tools/hatari/build.sh` — same source
tree, same tools, same console output. It compile-checks all 49 reconstruction modules
in about ten seconds.

## Usage

```
stemu [-d [X:]DIR] [-m MB] [-p PATH] [-v] [-t] [-E] PROGRAM [args...]

  -d [X:]DIR  map a host directory to a GEMDOS drive (default drive C)
  -m MB       emulated RAM in megabytes (default 8)
  -p PATH     initial GEMDOS working directory (default \)
  -v          trace Pexec and program loads
  -t          trace every GEMDOS/BIOS/XBIOS call
  -E          emit raw console bytes (do not filter VT52 escapes)
```

```bash
tools/stemu/stemu -d mydrive 'C:\HCC.TTP' FOO.C
```

## Why it can be this small

`docs/sozobon-oscalls.md` records a static analysis of all sixteen `.TTP` files in the tree,
re-measured 2026-09-07. Between them they reach **33 entry points** — 28 GEMDOS, 3 BIOS, 2 XBIOS —
and `os.c` implements **34** (28 / 4 / 2). The ones stemu actually has to satisfy are fewer: it runs
`HCC`, `JAS`, `LD` and `MAKE`, never `BATCHMON`, `CCD` or the `SZADB` debugger. The properties that
keep the emulator small:

- **Almost pure user mode.** No `move to/from SR`, no `rte`, no `usp` — but **not** no `Supexec`:
  see the shims below. The stock thirteen are pure; the HSC binaries are not.
- **No AES/VDI.** The dLibs `trap #2` binding is linked into every binary but never called.
- **No Line-A, no Line-F**, no low-memory system variables, no `0xFF8xxx` hardware access.
- Only BIOS console device 2, and `Pexec` mode 0 only.

So there is no vector table, no interrupt logic, and no hardware emulation to write.

### The shims the byte-identical build needed

Running the *original* compiler rather than the stock one widened the surface. These six exist for
`tools/hsc`'s `HCC`/`JAS`/`TOP`, and nothing in the stock thirteen calls any of them:

| call | what stemu does |
|---|---|
| XBIOS `Supexec` (38) | there is no user/supervisor distinction here, so it pushes the post-trap PC and jumps to the routine; the routine's `rts` resumes the dispatcher and its `D0` is the result. HSC's tools use it to walk the cookie jar looking for MiNT |
| BIOS `Setexc` (5) | stores the vector in low RAM and returns the old one. stemu never raises exceptions, so that is enough for the install/restore pairs the tools do |
| GEMDOS `Cconout` (2) | single-character console output, through the same VT52 filter as `Cconws` |
| GEMDOS `Tgetdate` (42), `Tgettime` (44) | host clock, in GEMDOS packed form — `hcc` stamps its output |
| GEMDOS `Fattrib` (67) | get returns a plain-file attribute; set is accepted and ignored |

The one call the HSC tools make that stemu does **not** implement is GEMDOS `Pdomain` (255), and it
has never been reached: the cookie jar is empty, so the MiNT probe's `beq` skips it. Populate a
cookie jar and the build stops with `unimplemented GEMDOS call`.

The one structural insight that makes the trap layer trivial: the dLibs crt0 dispatchers
pop their own return address *before* executing the trap, so at trap time `A7` points
exactly at the function-number word with arguments following. Handling is uniform — read
`fn` at `[A7]`, args at `[A7+2]`, result to `D0`, resume after the `TRAP`. The crt0's
inline `Mshrink`/`Pterm` traps have the same shape.

`SZADB.TTP` (the debugger) is out of scope: it is the only binary needing screen and palette
control. (`Setexc` is implemented anyway — the HSC tools install and restore vectors around their
own work, and it costs four lines.)

## Layout

| File | Purpose |
|---|---|
| `m68k.c/.h` | User-mode 68000 interpreter. Flat big-endian RAM, 24-bit addressing. |
| `prg.c` | `0x601A` loader: header, basepage, relocation, TPA layout. |
| `os.c` | Trap dispatch and the 34 handlers. |
| `fs.c` | Drive mapping, path translation, handles, DTA, `Fsfirst`/`Fsnext`. |
| `heap.c` | `Malloc`/`Mfree`/`Mshrink` over the TPA. |
| `main.c` | CLI. |

`Pexec` re-enters the same interpreter on a child TPA carved from the heap, and `Pterm`
`longjmp`s back. Memory and file handles are owned by the running process and reclaimed
on exit, exactly as TOS does — without that, a 49-module MAKE run exhausts both.

Any unimplemented opcode, unimplemented trap function, or out-of-range memory access is
a **hard failure** that prints PC and register state. A silently-wrong emulator would
produce subtly-corrupt `.o` files, which is far worse than a crash.

## Tests

```bash
tools/stemu/test/run.sh
```

An escalating ladder against the real Sozobon binaries, which are self-validating:

1. `ECHO.TTP` — argument passing, console output.
2. `SIZE.TTP` — file reads, `Fseek`, DTA (output cross-checked against an independent
   Python parse of the `.PRG` header).
3. `hcc` → `jas` → `ld` on `hello.c`, **then running the resulting `.PRG` under stemu** —
   the emulator builds and then executes its own output.
4. `NM.TTP` — symbol table of the built object.
5. `MAKE.TTP` — `Pexec` driving the toolchain.
6. **Arithmetic differential test** (`test/ARITH.C`) — 240 lines of 32- and 16-bit
   signed/unsigned divide, modulo, multiply and variable shifts, compiled by both the
   Sozobon toolchain under stemu and the host compiler. Output must match byte for byte.
   This covers the CPU areas most likely to be subtly wrong: `DIVU`/`DIVS` (including
   truncation direction), `MULU`/`MULS`, and the shift group.

## Notes

- Console output arrives as CRLF, because dLibs translates `\n` on the way out. Pipe
  through `tr -d '\r'` when comparing against host output.
- The tools drive the console as a VT52 terminal, so stemu filters VT52 escape sequences
  out of console output by default. In practice the toolchain emits only `ESC v`
  (wrap on), once per `hcc` run, which would otherwise show up as a stray `v` at the
  start of the line. The whole VT52 set is recognised, including the parameterised
  `ESC Y row col` and `ESC b`/`ESC c`. Use `-E` to pass the byte stream through
  untouched.
- GEMDOS handle 2 is AUX on real TOS; stemu maps it to host **stderr** so diagnostics are
  not silently discarded.
- **The handle table is 256** (`MAX_HANDLES` in `stemu.h`), not the 64 it started as. `LD` opens
  every object in its `-f` response file and keeps them all open, so the ceiling is the size of the
  link, not a fixed working set — and the byte-identical link lists 60 files. Exhausting it surfaces
  as `Cant open <file>` from LD, which reads like a missing file rather than a full table.
- Path lookups are case-insensitive (GEMDOS is; the host may not be). Note that `hcc`
  writes `FOO.s` with a lowercase extension.
- Sozobon's own `<types.h>`, pulled in by `<stdio.h>`, already typedefs `LONG`, `WORD`
  and `BYTE` — avoid those names in test sources.
