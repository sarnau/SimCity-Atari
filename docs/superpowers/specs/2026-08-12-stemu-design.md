# stemu — a minimal 68000 emulator for the Sozobon toolchain

Date: 2026-08-12

## Goal

Run the Sozobon Atari ST toolchain (`tools/sozobon/BIN/*.TTP`) on the host with **no TOS
ROM and no Hatari**, by emulating a user-mode 68000 and intercepting the Atari OS calls
the tools actually make.

`SZADB.TTP` (the debugger) is explicitly out of scope — it is the only binary needing
supervisor mode, exception vectors, and screen/palette control.

## The API surface (measured, not guessed)

Static analysis of the 13 in-scope `.TTP` files (see
`docs/sozobon-oscalls.md`) found **25 OS entry points** and nothing else:

- **GEMDOS (`trap #1`), 21:** Cconws(9), Dsetdrv(14), Dgetdrv(25), Fsetdta(26),
  Fgetdta(47), Dsetpath(59), Fcreate(60), Fopen(61), Fclose(62), Fread(63), Fwrite(64),
  Fdelete(65), Fseek(66), Dgetpath(71), Malloc(72), Mfree(73), Mshrink(74), Pexec(75),
  Pterm(76), Fsfirst(78), Fsnext(79), Frename(86), Fdatime(87).
- **BIOS (`trap #13`), 3:** Bconstat(1), Bconin(2), Bconout(3) — device 2 only.
- **XBIOS (`trap #14`), 1:** Gettime(23).
- **AES/VDI (`trap #2`): none.** The dLibs binding is linked in but has zero call sites.

`Pexec` is used in mode 0 (load & go) only.

## Key simplification

Every trap is executed by the dLibs crt0 dispatcher **in user mode**, and the dispatcher
has already popped its own return address. So at trap time `A7` points exactly at the
function-number word, with arguments following at `A7+2`. Trap handling is therefore
uniform: read fn at `[A7]`, args at `[A7+2]`, result to `D0`, resume after the `TRAP`.

**No supervisor mode, no exception frames, no vector table, no stack switching.** The
same rule also covers the crt0's inline `Mshrink`/`Pterm` traps.

Corroborating measurements: 70,994 instructions decode cleanly across the 13 tools with
zero undecodable words, using 116 distinct mnemonic forms of a plain 68000 — no 68020+,
no FPU, no Line-A, no Line-F, no low-memory system variables, no `0xFF8xxx` hardware.

## Architecture

`tools/stemu/`, C11, no dependencies.

| File | Purpose |
|---|---|
| `m68k.c/.h` | User-mode 68000 interpreter. Flat big-endian RAM, 24-bit addressing. |
| `prg.c/.h` | `0x601A` loader: header, basepage, relocation, TPA layout. |
| `os.c/.h` | Trap dispatch → the 25 handlers. |
| `fs.c/.h` | Drive mapping, path translation, handle table, DTA, Fsfirst/Fsnext. |
| `heap.c/.h` | Malloc/Mfree/Mshrink over the TPA. |
| `main.c` | CLI: `stemu -d <hostdir> C:\MAKE.TTP [args]`. |

## Data flow

`main` maps a host directory to `C:` → loads the `.PRG` → builds a 256-byte basepage
(`p_hitpa`, text/data/bss bases and lengths, `p_env`, Pascal command line at `0x80`) →
runs. Traps vector into `os.c`. `Pexec` recurses into the same interpreter on a child
TPA carved from the heap. `Pterm` `longjmp`s out with the exit code.

Console: `Cconws` / `Bconout(2)` → stdout; `Bconin` / `Bconstat(2)` → stdin.

## Pexec: recursive re-entry

One CPU struct, one flat RAM. `Pexec` saves registers, carves a child TPA out of the
heap, loads and relocates the child, runs the same interpreter loop until the child's
`Pterm`, then restores. This matches real TOS memory semantics (the child really is
carved from the parent's freed memory), so TPA-sizing bugs surface here rather than
being hidden by per-child isolation.

## Error handling

Unimplemented opcode, unimplemented trap function, or out-of-range memory access is a
**hard fail** printing PC, the offending word, and register state — never a silent
no-op. A silently-wrong emulator produces subtly-corrupt `.O` files, which is far worse
than a crash.

## Testing

Escalating ladder against the real binaries, which are self-validating:

1. `ECHO.TTP` — argument passing, console output.
2. `SIZE.TTP` / `NM.TTP` on a real `.O` — file reads, `Fseek`, DTA.
3. `HCC` → `JAS` → `LD` on `hello.c` — the full compile path, output written to disk.
4. `MAKE.TTP` on the generated SimCity tree — `Pexec`, `Fsfirst`/`Fsnext`, `Fdatime`,
   `Gettime`.

Byte-level differential comparison against Hatari output is explicitly **out of scope**.

Highest-risk areas, given direct attention rather than left to integration tests: CCR
semantics for `divu`/`divs` (including overflow), `muls`/`mulu`, the shift/rotate group
(`roxr.l` needs a correct X flag), and `movem` register ordering.

## Deliverable

A drop-in replacement for the Hatari step in `tools/hatari/build.sh`: same host source
tree, same tools, same console output, no ROM required.
