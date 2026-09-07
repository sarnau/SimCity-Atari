# Getting SIMCITY.PRG to link, and then to run

**Both goals are met.** `make link` drives the reconstruction through the original toolchain —
HSC/Sozobon `hcc`, `top123`, `jas` and Sozobon `ld`, on the host under the ROM-free
`tools/stemu` emulator — and the `SIMCITY.PRG` it writes **is the shipped one, byte for byte**.
It runs on a real (emulated) ST: title screen, terrain generation, building, saving and
reloading cities. See **[BYTE-IDENTICAL-LINK.md](BYTE-IDENTICAL-LINK.md)** for how the last
bytes were closed; this file is the runnable track — how the link was made to work at all, and
the runtime bugs the emulator found.

Run it with `tools/stemu/link.sh` (writes `build/link/`), or `make all` for the whole gate.

> Written as it happened, so the early sections describe states the build has long left. Where a
> conclusion was later shown wrong — and one big one was — it is marked rather than deleted: the
> reasoning that produced it is the useful part.

## What works now ✅

- **The full toolchain runs under stemu** — `HCC` (compile → `.s`), `JAS -o` (assemble → `.o`),
  and `LD -b -f` (link). The `CC` driver does *not* work (it spawns `cpp`/`top`/`jas` via
  `Pexec`, which stemu doesn't implement), so the recipe chains `HCC` then `JAS` explicitly.
  **`HCC` is the HSC one** (`tools/hsc/HCC.TTP`), not the stock Sozobon build beside it — they are
  different compilers, and only the HSC one emits the shipped code. The `top` v123 optimiser runs
  on the **host** between the two passes, because it cannot run inside the emulator; skipping it
  cost 9,314 bytes of TEXT.
- **All C/data modules compile *and* assemble to Sozobon `.o`.**
- **`LD` links the whole program** — every C and data object, the hand-asm objects, and the 25
  archive members the original pulls, each listed individually at its own address. Nothing is
  stubbed and nothing is undefined.

Sozobon `LD` limits, as finally measured in the binary rather than guessed from symptoms
(`cmpi.w` against each table's count, in `LD.TTP`):
- **60 files**, **100 objects**, **1000 symbols**, **200 skips**. The 60-file table is the binding
  one, and it is what forces objects to be merged before the archive members will fit.
- **Per-object size** — a single `.o` bigger than ~80–270 KB fails silently (`DATA.O` at 273 KB
  did; `DATA2.O` at 82 KB links).
- Plus `-b` (low-memory mode) and an `-f` response file (TOS caps the command line at 127 bytes).

> An earlier note here said "≥47 object modules fail regardless of size (46 link, 47 don't)". That
> was the symptom of the 60-**file** cap being reached with the archives counted, not a 47-object
> limit; the link carries 60 files today.

## The Sozobon C dialect (K&R)

Sozobon `hcc` is a **K&R** compiler — this shapes the whole reconstruction, and is why the C
compiles cleanly under it. It **rejects** every ANSI prototype with typed parameters
(`int f(short x);`) and all `(void)` parameter lists; it **accepts** empty prototypes (`int f();`),
K&R definitions (`int g(x) short x; { … }`), `typedef enum { … }`, and `unsigned long long`. So the
sources are K&R throughout — empty `()` prototypes plus `RET name(a, b) TYPE a; TYPE b; { … }`
definitions. `recon/kr_convert.py` did the original conversion; the generators emit K&R, and
`recon/gen_atari_build.py` down-converts any remaining ANSI `(void)` params to `()` for the build.

Other Sozobon rules found by compiling (they explain constructs across `src/` and the generators):

- **`int` is 16-bit** (== `short`) — see the `int`-vs-`short` convention in `CLAUDE.md`.
- `NULL` must be defined (in the prelude); the float `f` suffix (`1.0f`) is rejected; **declarations
  must precede statements** within a block; `gemdos()`/`bios()` return `long` (callers rely on it).
- **`&array` and `&function` are "not lvalue"** (K&R decays them), so the data tables reference
  arrays/functions **bare**, never `&name`; a `char *` pointing at a printable string is inlined as
  a string literal.
- Sozobon's own `<types.h>` (pulled in via `<stdio.h>`) already `typedef`s `LONG`/`WORD`/`BYTE`; a
  colliding typedef surfaces as a confusing "bad 2nd decl" at a `types.h` line number.

## Blocker #1 — `data.c` too big for LD — **SOLVED** ✅

`data.c` (546 KB of initializers — two 320×256 screen bitmaps + the number/pointer tables)
assembled to a 273 KB object that LD rejects. `recon/split_data.py` carves it, **byte-for-byte
unchanged**, into 3 parts — `data.c` (all the number/pointer tables, ~110 KB `.o`) plus one file
per oversized screen bitmap, each named after its array: `title_screen.c` and
`scenario_select.c` (~82 KB `.o` each) — keeping every part under the size limit *and* the total
at 44 modules (under the count limit). Every global keeps its single definition; cross-file
references resolve through the `simcity.h` externs. Re-run it (idempotent) after regenerating
`data.c`; it re-merges its own carved files first, so the split always reflects the latest `data.c`.

## Blocker #2 — `LD` aborted silently under stemu — **SOLVED** ✅

For a long time *every* link produced a 350-byte stub and `LD` exited 1 with no diagnostic —
wrongly attributed to "unresolved hand-asm". The real cause was in **stemu**: GEMDOS exposes the
character devices as **negative handles** (`-1` CON:, `-2` AUX:, `-3` PRN:), and Sozobon `LD`
writes its status/error text (including the `Undef …` list) to CON: via handle `-1`. stemu's file
ops only accepted handles `0..3` and `6..63`, so LD's very first console write returned `EIHNDL`
(`-37`) and LD bailed *before* printing anything — the 350 bytes were just the header + crt0 it
had already emitted. Teaching stemu's `Fread/Fwrite/Fclose/Fseek` about handles `-1..-3`
(`tools/stemu/os.c`, `IS_STD_HANDLE`) fixed it: **LD now runs to completion, resolves all C + data
+ asm objects, and prints a real undefined-symbol list.** (The header it wrote even under the bug
was already correct — proof the resolve pass had always worked.)

## Blocker #3 — the 25 undefined "glue" symbols — **SOLVED** ✅ → a full-size PRG links

With LD running, the link resolved everything except **25 symbols** the reconstruction *declares*
in `simcity.h` and *calls* but never *defines* — the thin OS/libc glue layer under the game.
`src/osbind.c` (a new module) now defines them, and the link writes a **complete 264 KB GEMDOS
`SIMCITY.PRG`** (magic `0x601a`, real relocation table; text 87 KB / data 172 KB / bss 108 KB,
bracketing the shipped 81/171.5/116 KB). The 25 grouped as:

- **OS-trap wrappers** — `osbind.h` gives these only as call-site *macros* (`#define Physbase()
  xbios(2)`), so code that takes their *address* emits an undefined `_Physbase`. `osbind.c` `#undef`s
  the macro and gives a real body via the dLibs `gemdos`/`xbios` dispatchers. **Correct.**
- **tiny libc + GEMDOS + FFP** — `abs`, `memsetw`, `dos_open`/`dos_create`/`get_cwd`, and
  `fp_itof`/`fp_ftoi` wrapping `LIBM.A`'s `fpltof`/`fpftol`. **Correct.**
- **`linea_init`** — a raw `dc.w 0xA000` Line-A opcode, emitted in the JAS asm unit (it can't be C).
- **Atari lowmem / hardware globals** (`nvbls` 0x454, `_vblqueue` 0x456, `conterm` 0x484,
  `vid_sync_mode` 0xFF820A) — **Correct.** `simcity.h` declares these as absolute-address *macros*
  (`#define nvbls (*(short *)0x454L)`), so each use compiles to a direct absolute load/store at the
  real cell — exactly as the original addressed them — with no symbol to link. (Two dead ends ruled
  this in: a JAS absolute equate `_nvbls .equ 0x454` assembles and `NM` shows a proper global-abs
  symbol, but Sozobon LD then *truncates* the executable when an object exports one; and a plain C
  RAM definition would resolve the link but read a copy, not the real cell. `recon/gen_source.py`
  emits any global at `addr < 0x30000` or `≥ 0xFF0000` in this macro form.)
- **`srand` (a game RNG)** — **Reconstructed.** It was a placeholder for `sim_rand_mix()`: the
  Ghidra originals (DoResidential/DoCommercial/DoIndustrial/DoBridge) show every growth/drawbridge
  roll is `sim_rand_mix()` (the additive step over `g_sim_rng`, no argument), so `zones.c`/`bridge.c`
  now call it directly and link against the **byte-exact** `rng.s`. (`do_bridge`'s fictional `seed`
  parameter — the original is `void` — was dropped too.)
- **the `lzss_*` city-file codec** — **Reconstructed** (in `cityfile.c`). A resumable Okumura LZSS
  (4 KB ring reusing `g_minimap_bitmap`), reconstructed 1:1 from the 6-state coroutine at 0x40662 /
  0x406a2 and validated byte-for-byte against a reference on all bundled `.PSN` scenarios (which
  decode to valid 27248-byte cities) - in both the source-refill and output-quota resume paths.

**What this milestone is and isn't.** It *is* proof the reconstruction is structurally complete and
self-consistent: every C + data symbol resolves and a valid, correctly-sized executable links. The
bring-up glue is now all reconstructed (lowmem macros, `srand` → `sim_rand_mix()`, the LZSS codec).
It is *not yet* a faithful running game — the `connect/render/sound` hand-asm is still inert
link-stubs (Blocker #4). stemu has no AES/VDI, so it builds but can't run the PRG; running needs
Hatari + a licensed TOS ROM, then runtime debugging.

## Blocker #4 — a *correct* hand-asm port — **SOLVED** ✅ (all 6 modules real)

**All six hand-asm modules now link as real code — no stubs.** Five (`rng.s`, `mouse.s`, `geom.s`,
`render.s`, `connect.s`) translate to linkable `.o` via `recon/gnuas_to_jas.py` (rules: strip `%`;
`_`-prefix known globals; `(disp,reg)` → `disp(reg)`; drop the `.s` branch suffix and the `.w` on
`link` — both crash JAS; expand `.rept N`/`.endr`; `.word 0x… | <instr>` → the real instruction;
absolute `jsr 0xADDR.l` and `bcs <func>-2` return-tail branches → symbols / a shared `asm_ret_shim`;
hex→decimal; CRLF). `render.s` had **no** position-dependent refs; `connect.s` had three return-tail
branches.

**`sound.s` needed a different technique** and gets it in `recon/gen_sound.py`. The driver sets
`a3` = 0x42026 (via `lea -0x69c(pc),a3`) and addresses its state by **fixed offsets from `a3`** —
state interleaved with the code (`snd_tempo_step` @0x426bc, the psg shadows @0x428da, …). `off(a3)` is
inherent to the encoding, so there is no symbolic escape: the whole `0x42026..0x430bc` region must
keep its **exact byte layout**, which JAS's instruction re-encoding (internal `jsr`→PC-relative,
branch auto-sizing) destroys — a translate-and-link prototype got only 7 of 17 functions onto their
exact offsets. The fix sidesteps the assembler entirely: emit the region as **verbatim `dc.b`** (never
optimized, so byte-exact by construction) with entry-point labels, and patch *only* the references
that must relocate — found from the **real disassembly**, not byte-scanning (which is fooled by data):

- 6 internal `jsr play_sound`/`jsr sound_voice_free` and 4 external `tst.w g_sound_enabled` → keep the
  opcode word, replace the 4-byte address with `dc.l symbol` (labels planted in the blob, or the
  external `_g_sound_enabled`). Exactly **10** patch sites, all in the `play_*` functions.
- The 4 ST hardware regs (psg 0xFF88xx, vid_sync 0xFF820A, mfp 0xFFFA01) are absolute but **fixed** in
  every build → left verbatim. Every branch, `bsr`, and PC-/a3-relative access is position-independent
  within the blob → left verbatim.
- `a3` = 0x42026 lands 0x696 below `snd_tempo`, in unrelated code the driver never dereferences (min
  a3 offset is 0x696), kept only as verbatim layout padding so the `lea` still computes the right base.
  The unsourced `play_sound` helper (0x4264e, a `Super()` wrapper round `sound_load_dispatch`) is in the
  blob.

**Verified byte-exact:** the reconstructed region is 4246 bytes and differs from the original in
exactly 30 bytes — all inside the 10 relocated addresses, zero unexpected — so every a3/PC-relative
reference lands identically to the original. All 17 entry labels sit at their exact byte offsets. The
region is appended into the `ASMJAS` object (a 47th separate `.o` overflows Sozobon LD's 46-object
table). `make link` now writes a **complete 275 KB `SIMCITY.PRG` with no stubs anywhere**.
(`recon/gen_sound.py` reads the region bytes from GhidraMCP, so `make link` needs it running — same
as `make verify-asm`.)

## Steps to a running binary — all done

1. ~~Split `data.c` → link all C/data objects.~~ **Done.**
2. ~~Get `LD` to run under stemu.~~ **Done** (Blocker #2).
3. ~~Define the 25 glue symbols → LD writes a full-size PRG.~~ **Done** (Blocker #3) — `make link`
   now produces a complete 264 KB `SIMCITY.PRG`.
4. ~~Alias the lowmem/hardware globals; reconstruct `srand` and the `lzss_*` codec.~~ **Done** —
   lowmem macros in `simcity.h`, `srand` → `sim_rand_mix()` (byte-exact `rng.s`), LZSS in
   `cityfile.c` (validated against the `.PSN` scenarios). No bring-up glue remains.
5. ~~Port the hand-asm for real to replace the inert link-stubs.~~ **Done** (Blocker #4) — all 6
   modules real (`render`/`connect` translated, `sound` as a byte-exact `dc.b` region); **no stubs
   remain**, `make link` writes a complete 275 KB `SIMCITY.PRG`.
6. **Run + debug under Hatari + TOS** — the remaining phase, now underway (the *runtime-debugging
   loop*). `tools/hatari/run.sh` runs the linked PRG on a real (emulated) ST with GEM; the `orig`
   control boots to the SimCity title, proving the harness.

   **`NO_COPY_PROTECTION=1` for automated runs.** A few seconds into a session the game raises
   its manual-lookup dialog and blocks on it, which stops every unattended run at the same
   place. `NO_COPY_PROTECTION=1 tools/stemu/link.sh` (and the same on `tools/stemu/build.sh`)
   passes `-DNO_COPY_PROTECTION` to hcc for every module, and `copy_protection_check_task()`
   then sets `PROTECT_PASSED` and parks itself instead of asking. The task is still created and
   still parks, so the task ids are unchanged — `g_main_task_id` and `g_sim_task_id` are
   compared against them. **The flag is off by default and must stay off** for the byte-identical
   build: with it set the binary is deliberately not the shipped one (666 bytes shorter), so
   `make prg` and `link.sh`'s own `vs shipped` line both stop matching. `HCCDEFS` takes any
   other `-D` the same way. `shot` mode prints a filtered crash
   summary, and **`recon/mapcrash.py`** maps a crash PC back to `module.c:function+offset` (RAM PC −
   load base → TEXT offset → LD map → object → `NM` → function; the GEMDOS load base 0x12596 is stable
   for this Hatari/TOS config). The loop = run → read crash PC → `mapcrash` → fix the C → relink → repeat.

   **Bugs found/fixed so far:**
   - *Address error at `create_window`* → `get_tree()` returned `1`: the reconstruction expects the
     original's address-returning `rsrc_gaddr`, but the linked **GEMFAST** binding is the standard
     3-arg `rsrc_gaddr(type,index,&addr)` that returns a *status*. Fixed with an `rsrc_addr` shim in
     `objtree.c` (adapts the 3 RSC helpers to GEMFAST). This is a class of bug: where the original's
     AES/VDI binding convention differs from GEMFAST's, the runnable build needs a shim.
   - *Illegal instruction at `PC=0x6f7ee`* (a wild jump into heap, sledding through a linked-list
     pattern) → traced via Hatari CPU history + a memory-write watchpoint to **infinite recursion**
     in `sound_stop()`: it calls `sound_silence_super()`, but that compiles to a `jsr` to *itself*.
     **Root cause — the decisive one: Sozobon's object format truncates symbols to 8 chars including
     the leading `_`.** So `_sound_silence_super` and `_sound_stop` both become `_sound_s`, and the
     linker (silently, as one of ~468 `Double def` warnings) collapses them — the call misfires to
     `sound_stop`. This is *systemic*: the whole `sound_*` family collides (`_sound_s`, `_sound_l`,
     `_sound_v`), as do `_tool_*`, `_draw_ma*`, `_graph_*`, `_obj_*`, … Any two reconstruction symbols
     sharing a 7-significant-char prefix silently resolve to one address. The earlier "harmless 468
     Double def" note was **wrong** — they misdirect calls, and are the next hard wall.

   - *Symbol collisions* → **fixed** by `recon/mangle_syms.py`, a build-time pass that renames every
     colliding reconstruction-defined symbol to a unique `Q<hex>` (keying off C-source definitions —
     the full names survive only there, `hcc` truncates in the `.s`), applied consistently to the
     staged C (`gen_atari_build.py`) and asm (`ASMJAS.S`, via `link.sh`). *Subtlety:* Sozobon LD also
     has a fixed symbol-table capacity, so de-colliding *everything* (579 syms) overflows it — we
     mangle only groups containing a **callable** (229 syms, the call-misdirection class); pure
     data↔data collisions stay merged (latent, not a crash). Double def 468 → 243, all `Undef` = 0.
   - *Privilege violation in `sound_silence`* (`move #$2700,sr` in user mode) → `play_sound`/
     `sound_stop` in `sound.c` had their `Super(0)` supervisor-entry commented out. Implemented them.

   - *The cooperative scheduler never ran any task* (blank window, spinning in `task_scheduler`) →
     **two** bugs, both now fixed:
     1. *No real context switch.* `task_yield`/`task_resume` are the coroutine SP-swap — un-expressible
        in C (the `(void*)0` sentinel), so tasks were resumed but never actually entered. Added the
        byte-exact `src/asm/sched.s` (`task_yield_l`/`task_resume`, verified 49/49) and removed the two
        sentinel C bodies from `scheduler.c`.
     2. *Garbage task countdowns* — the decisive one, found by dumping `task_timer_table` from Hatari
        RAM (note: DATA/BSS operands are GEMDOS-relocated by +load_base, so a global's runtime address
        is its `file_immediate + 0x12596`, **not** the file immediate — that cost several wrong-address
        dumps). `task_sched_timer(task,long ticks)` and `task_yield(long)` take **long** delays, but
        K&R `hcc` does **not** coerce `int`→`long` at a call, so `task_yield(2)`/`task_create`'s
        `start_delay` pushed only 16 bits → `countdown = delay<<16 | stack_junk`, a huge value the VBL
        decrement never drives below 1, so the scheduler never woke anything. Fixed by casting to long
        at the boundary: a `task_yield(t)` macro in `simcity.h` routing through the asm entry
        `task_yield_l` (a plain self-referential macro OOMs Sozobon's cpp; `(task_yield)(...)` is
        rejected by hcc — hence the renamed entry), plus `(long)start_delay` in `task_create`. Also
        taught `gnuas_to_jas.py` to underscore a module's own `.globl` exports (the new `task_yield_l`
        has no Ghidra counterpart, so it wasn't being prefixed → `Undef _task_yi`).

   - *Bus error in `get_tile_at_pixel`* (`tiles.c:13`, fault addr `0xfffffffe`) once the sprite tasks
     ran → **signed/unsigned bug**. The original shifts the pixel coords with `lsr.w` and bounds-checks
     with `bhi`/`bls` (UNSIGNED), so an off-map sprite coord like `0xfffe` shifts to `0x0fff > 0x77` and
     returns UNKNOWN. The reconstruction declared `int x, y` (signed) → `asr.w` + signed `< 0x78`, so a
     negative coord slipped through and indexed `map_col_ptrs[negative]` → wild pointer. Fixed by making
     the params `unsigned int` (restores `lsr`+`bcc`, verified against the original's disassembly).

   - *Only `refresh_window2_task` ever ran; `main_task`/`sim_task` starved* (GEM desktop showed
     through — no title screen). The scheduler + every call into it were validated **identical to
     Ghidra** (decompile-level compare of all 13 scheduler functions + `main`'s create sequence, plus
     a disassembly check of the compiled scan loop), so the logic was faithful — the corruption was
     **data↔data 8-char symbol merges**, the class the mangler deliberately skipped as "latent":
       - `_task_st`: `task_stack_top`+`task_stack_limit` merged into ONE cell — `task_init`'s second
         write clobbers the first, so all task stacks were carved down from `_break`, **on top of the
         live heap** (runtime dump showed `task_stack_top=0x6df86` = just past BSS = the break).
       - `_g_curre`: `g_current_task` (the scheduler's current-TCB pointer!) merged with
         `g_current_notice`/`g_current_tool`.
       - `_g_windo`: `g_window_table` (the WINDOW[4] table) merged with `g_window0_tree`/`g_windows`.
       - `_g_task_` (`g_task_quit`), `_g_main_` (`g_main_task_id`↔`g_main_win_title`), `_g_sim_r`
         (`g_sim_rng`↔`g_sim_reset_flag`), and ~90 more groups.
     The runtime resume trace read `[slot 0, slot 3, slot 0]` then nothing: refresh entered, made its
     one `task_yield(0)` (re-parking into freed slot 0), was resumed once more, then wedged in
     AES/window code on its heap-overlapping stack — never yielding again. Fixed by extending
     `mangle_syms.py` to de-collide data groups too. Sozobon LD's symbol table caps the link at
     ~265 mangled names (empirically: 261 links, 267 overflows), so `DATA_GROUP_BUDGET = 15` groups
     are de-collided, hand-curated in `_CRITICAL_GROUPS` for the boot→title path (task stacks,
     current-task ptr, window table, quit flag, task ids, sim RNG, titles/trees, dialog state, blit
     base, cursor box, city/census, clip, event mouse). ~96 data groups remain merged — latent bugs
     to revisit if symptoms match (or if LD's table can be enlarged).

   **Milestone (at the time):** the reconstruction **boots to the title screen**: GEM init, all four
   game tasks *run* (`g_main_task_id=1`, `g_sim_task_id=2` verified at runtime), the VBL tick +
   sound driver fire every frame, `main_task` reaches `run_title_screen()` — the title palette is
   set, the fullscreen window is up, and it waits in `form_do` for a mouse click.

   **Where it got to.** It plays. Start a new city and the generator lays down terrain; the tool
   palette builds roads, zones, power lines and a power plant; the zones develop, the RCI demand
   flips from residential to commercial as the population grows, and the Evaluation window returns
   a census, an assessed value and a score. Cities save to a 27,248-byte `.CTY` that the **shipped**
   binary loads and renders identically. Driving that unattended is what
   **[tools/hatari](../tools/hatari/)** and `NO_COPY_PROTECTION=1` are for.

7. **Input injection: the headless loop drives the game itself.** `recon/gen_inject.py <action>`
   generates Hatari `--parse` breakpoint scripts that force a `form_do` call site's *return value*
   (breakpoint ON the `jsr`, set `d0=<object>`, `pc=<return addr>` — deterministic, no mouse
   synthesis / window-scaling / timing races). Call sites are re-decoded from the current binary
   every run (they shift per relink): function start via LD map + NM, then the Nth `jsr abs.l`
   (source call order is stable). `run.sh` passes it via the `PARSE` env var:
   `PARSE=$(python3 recon/gen_inject.py newcity) tools/hatari/run.sh recon shot`.
   The `newcity` action chains two gates: title `form_do`→1 (New City), then
   `run_centered_dialog`'s `form_do`→8 (the name/difficulty dialog; Easy + "HERESVILLE" preselected).

   With it the loop found + fixed the next layer:
   - *Illegal instruction in `draw_map_tile` at the first map draw* → **JAS assembler bug**: the
     static bit-ops on a DATA register (`btst/bchg/bclr/bset #n,dR`) are emitted with a LONG
     immediate (6 bytes) instead of the architectural WORD immediate — the stray word executes as
     an illegal opcode. 37 broken sites (render.s tile-animation checks + connect.s road/rail
     masks). Memory-EA immediates assemble correctly. Fixed in `gnuas_to_jas.py` by emitting the
     exact opcode words (`dc.w`) for the `#n,dR` forms.
   - **JAS assembler bug #2, MOVEP** (found 2026-09-05 by measuring the link's asm against the
     original routine by routine). JAS mis-assembles `movep` in two ways: the 16-bit displacement
     word is never emitted at all (`movep.l d0,64(a2)` becomes the two opcode bytes alone), and in
     the memory-to-register direction the two register numbers land in each other's fields
     (`movep.l 0(a3),d4` came out as `movep.l 0(a4),d3`). Nothing diagnoses it, and the damage is
     not local: the missing word makes the NEXT instruction's first word decode as the
     displacement, so the whole stream after a `movep` is something else. 51 sites. `movep` is how
     a chunky value is written across the ST's four interleaved bitplanes, so this had silently
     corrupted `blit_bitmap`, `draw_map_tile` and all four minimap draws — the entire renderer.
     Fixed the same way, `dc.w` opcode + displacement, with a hard error if any `movep` form
     reaches the output unrewritten.
   - **Not a bug, but worth knowing**: `jsr sym` for a symbol defined in the same unit assembles
     to a PC-relative `bsr.w` (4 bytes) rather than the original's 6-byte absolute `jsr`. Writing
     `jsr sym.l` to force the long form makes it *worse*: JAS then emits an undefined-symbol
     relocation, and LD resolves an undefined symbol to 0 silently, so the call goes to address 0.
   - **`make verify-jas` now checks for the next one instead of waiting for a symptom.**
     `recon/jas_roundtrip.py` takes every distinct instruction in `src/asm/*.s`, runs it through
     `gnuas_to_jas` exactly as the link does, assembles the original with m68k-elf-as and the
     translation with JAS, and compares the machine code. Both sides go to an OBJECT, so an
     undefined symbol is a relocation with a zero field on both; the DRI relocation table gives
     the mask, because GNU/ELF keeps the addend in the relocation while DRI writes it into the
     field. 1424 forms, 540 of them branch/call forms that are deliberately not compared.
     Currently 0 differ; with the two workarounds removed it reports all 48 broken sites, which
     is the regression test for the check itself. It compares each instruction in ISOLATION, so
     it covers encodings - which is where both bugs were - and not context-dependent faults.
     Side effect: `expand_ea_macros` now knows ffp.s's spellings of the immediate-EA macros
     (`andl_ea`/`cmpw_ea`/`subw_ea`, no `i`), which it had never expanded. Nothing was broken by
     that, because ffp.s is not in `ASM_ONLY` - but an unexpanded macro call reaches JAS as an
     unknown mnemonic and JAS dies printing nothing, which reads as an emulator fault.
   - After the fix, the flow reaches the **fully-rendered New City dialog** (game menu bar, the
     city-name generator producing "HERESVILLE", Easy/Medium/Hard buttons, OK) — real GEM
     rendering of a real game dialog — then creates the city... and bounced back to the title:
     `MSG_NOTICE_IMPEACHMENT` fired immediately (`messages.c` sets `g_return_to_title = YES`).
     Diagnosed at the time as garbage from the ~96 still-merged data groups (`_g_last_` merges
     NINE symbols including `g_last_message` into one cell), and that was right: it went away when
     the globals were distributed to their owning modules, which the byte-identical BSS layout
     required for its own reasons. The prescription — spend more of a scarce symbol budget — was
     wrong; the budget was never scarce.

   **~~The wall~~ — it was not a wall.** The note here said Sozobon LD's symbol table is a hard
   fixed array tolerating ~265 extra de-collided names against the +579 full de-collision would
   need, and listed three escape routes. The real number is **1000 symbols** (`cmpi.w` in
   `LD.TTP`, alongside the 60-file, 100-object and 200-skip siblings), and the budget was never
   the problem: the collisions went away when the globals moved out of the catch-all `data_bss.c`
   into the modules that own them, which is what the byte-identical layout required anyway. No
   file-scope group is merged today, and `make verify-asm-syms` fails the build if one returns.
   The remaining blind spot is function-local statics, which emit no symbol at all.

8. **After the crashes stopped, the emulator became a measuring instrument.** The same harness that
   found the JAS bugs by crashing now answers questions the static tree cannot settle, by dumping
   memory instead of reading screenshots: `pause`, then `debug savebin <file> <addr> <len>`, several
   dumps from one instant, compared offline.

   Two questions were settled that way on 2026-09-06, both about claims that had stood in the
   comments for months:
   - **The map view's offscreen is 19 tile rows, not 20.** `g_map_offscreen` is 19,456 bytes while
     the MFDB beside it declares 256×160 = 20,480. Dumping the screen and the buffer together showed
     buffer scanlines 0..151 on screen byte for byte and line 152 nowhere — nothing reads `fd_h`;
     `blit_bitmap` takes only `fd_addr` and gets its extent from the object rect. The array is
     exactly the right size and the 160 is inert.
   - **The graph's axis labels are digits only.** `graphs.c` indexes glyphs as `*p - '0' + 18`, so a
     `'-'` would land on a dither-ramp glyph; but `int_rjust_format` shifts its digits back over the
     space padding, and the only value drawn this way is the year, so it never happens. Every 8×8
     cell of the live `g_graph_bitmap` was matched against the glyph table: `1965` and `1970`, digit
     glyphs and nothing else.

   Two traps in the technique. **Derive the load base** from a run of *unrelocated* data —
   `g_tile_images` matched all 961 images verbatim, where relocated code never matches the file and
   so looks like a wrong base. And **a dump of zeros is ambiguous**: the first probe read zeros at
   correctly-computed addresses because the city had never loaded (`CITIES` was word-split on a path
   containing a space, so no city reached the emulated drive — fixed since). Check the screenshot
   before re-deriving anything.

With the link clean, a **byte-identical** rebuild became reachable — and the assessment below,
which said it was not, is worth reading for how it went wrong.

## Byte-identical rebuild — the assessment that was wrong

This section used to conclude that a byte-identical rebuild was out of reach. It is worth keeping,
because the reasoning was sound and the *measurement under it was not*.

The argument was: a byte-identical rebuild hinges on whether the reconstructed C compiles to the
original bytes, `recon/measure_c_match.py` measures exactly that, and the answer was

> ~7% overall byte-match; no function above ~13%.

from which it followed that reaching 100% meant re-deriving all ~370 C functions as a byte-matching
decompilation — "the largest possible scope of work", and not something the clean compile and
byte-exact assembly implied.

**What the 7% actually measured was the wrong compiler.** Two things were wrong with the build under
the number, and neither was visible in it:

- **The compiler was a different program.** The shipped binary was built with the **HSC** fork of
  Sozobon — "Sozobon 1.33i", Lepore's, `hcc` v121 with the `top` v123 optimiser, March 1990 — not
  the stock Sozobon in `tools/sozobon/BIN`. They compile the same source to different code, and the
  optimiser pass was missing entirely; adding it was worth 9,314 bytes of TEXT on its own.
- **The C had dropped the `register` declarations.** They are not decoration to this compiler: they
  decide which values live in `d3`–`d7`/`a3`–`a5`, and therefore most of the instruction stream.
  Restoring them accounts for much of the rest of the gap.

With the right compiler, the right optimiser and the register declarations back, the same
reconstruction compiles to the original bytes — **every one of them**. The C did not need to be
re-derived function by function; it needed the toolchain identified precisely enough that the
question could be asked honestly.

The lesson, which cost the most: **a low match figure is a hypothesis about the compiler before it
is a verdict on the source.** The measurement was correct and the inference from it was not, because
the thing being compared against was not the thing that built the binary.

**Where it stands now:** `make link` and `make prg` both reproduce `SIMCITY.PRG` byte for byte
(257,576 bytes, sha256 `24a21af6…88571d`), and `make all` is the gate. Byte-identity does not make
the C a decompilation artifact — it is still written to be read — but it does mean any change to it
is checked against the original within one build.
