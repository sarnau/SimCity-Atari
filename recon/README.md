# SimCity Atari ST — C reconstruction (Phase 1)

First-pass source tree generated from the annotated Ghidra database (500 named
functions, 924 typed globals, 51 enums, 24 structs). This is **Track B** of the
reconstruction plan — a faithful, buildable-toward port, not a byte-matching decomp.

## Pipeline
1. `recon/export_ghidra.py` — dumps the live Ghidra DB (via the GhidraMCP HTTP API
   at :8089) to `recon/ghidra_export.json`: every function (decompile + recovered
   prototype + plate comment), global (addr + type), enum (members), struct (fields).
2. `recon/gen_source.py` — generates:
   - `include/ghidra_prelude.h` — Ghidra pseudo-C base types (byte/ushort/uint/…)
   - `include/simcity_types.h` — 51 enums + 24 structs (structs in dependency order)
   - `include/simcity.h` — 924 `extern` globals + 500 function prototypes
   - `src/{00_crt0_dlibs,10_sim_core,20_ui_render,30_gem_fp_lib}.c` — decompiled
     bodies grouped by address band.

Regenerate after more Ghidra work: `python3 recon/export_ghidra.py && python3 recon/gen_source.py`

## Status
- **Headers are close to clean** — real types/enums/structs applied this session.
- **`src/*.c` (band files) are Ghidra pseudo-C** (`undefined4`, `CONCAT22`, register
  artifacts): a *starting point*, NOT yet compilable.
- **C vs. assembly — the LINK rule.** In this binary a Sozobon-C function always opens
  with `link.w A6,#-N`. Any function whose first instruction is *not* `link` was
  **hand-written in 68000 assembly** (which is why it uses register-passing conventions
  that decompile as artifacts). Those stay as assembly: `.s` modules under `src/asm/`,
  transcribed to GNU-as (`m68k-elf-as`) Motorola syntax by `recon/ghidra_to_gas.py`
  (absolute addresses resolved to global/function names, branch targets as `Lxxxxx`,
  immediate-EA `and/or/add/sub/cmp` as `.word`) and **verified byte-exact** against the
  original binary by `recon/verify_asm.py` (`make verify-asm`). They are **never**
  reconstructed as C. Check the first instruction before hand-cleaning anything.
- **Hand-cleaned C modules** (Phase 4) live as real named files and supersede the band
  bodies — C functions only: `src/traffic.c` (traffic driver + tile predicates),
  `src/disasters.c` (earthquake + explosion), `src/zones.c` (R/C/I zone handlers +
  population helpers), `src/sprites.c` (sprite direction/spawn + train movement +
  ship/helicopter/airplane generators, collision/geometry helpers, and fire/explosion spawners),
  `src/tiles.c` (tile predicates/accessors), `src/eval.c` (zone demand scoring),
  `src/problems.c` (the SendMessages advisory dispatcher + the city score/rating),
  `src/finance.c` (yearly
  taxation + budget funding allocation), `src/budget_dialog.c` (budget dialog population,
  tree 14), `src/special_zones.c` (seaport/airport/power/fire/police/stadium/nuclear
  per-tick handlers + fire_zone damage), `src/bridge.c` (drawbridge raise/lower
  animation), `src/mapscan.c` (the per-tile dispatcher + the pop-density and
  pollution/land-value overlay scans), `src/terraform.c` (the full map generator:
  generate_terrain/make_island, the river random-walk + brush plotters, lakes, tree-splash,
  and river/tree edge smoothing), `src/zone_build.c` (zone grow/decline building placement +
  industrial smoke animation), `src/rci.c` (the RCI demand engine sim_frame, with all FFP
  constants decoded) — faithful, readable C with the artifacts
  removed, using the TILE_TYPE enum (never raw hex).
- **GEM application-layer modules** (Phase 4, UI) — SimCity's own window/dialog/menu code,
  driving the AES/VDI only through the GEMFAST wrappers (the binding library itself is NOT
  reconstructed): `src/window.c` (window lifecycle over g_window_table[WINDOW_ID]),
  `src/window_events.c` (AES message dispatch, zoom toggle, title bar, and the background
  window-refresh task refresh_window2_task),
  `src/dialog.c` (modal RSC-form runners + object/key handlers),
  `src/menu.c` (menu dispatch, enable/disable, keyboard shortcuts + the MONEY cheat),
  `src/map_window.c` (minimap loop + click, editor-map scroll/slider/size messages,
  setup_map_legends minimap renderer),
  `src/graphs.c` (graphs window loop, the R/C/I demand bar graph, and the history-trend plotter),
  `src/city_dialogs.c` (new-city, zone-query and yearly-evaluation dialogs),
  `src/edit_window.c` (the main editor window loop, keyboard/tool handling, and the
  tool drag-placement interaction), `src/notice.c` (the pending-notice flasher +
  scrolling-ticker loader), `src/map_view.c` (editor map-view pan/centre, scroll-bar +
  affordable-tool sync, the sim scan-cursor step, and the overlay-cell -> query-level map).
- **Rendering-pipeline C** — `src/render.c` (the GEM USERDEF image callback, Cohen-Sutherland
  line clipping, the map/minimap view boxes, the go-to blink, and the zone/stadium/anim tile
  stampers).  The heavy raster primitives (blit_bitmap, blit_offscreen[_masked], draw_map_tile,
  draw_line, the draw_minimap_* family, animate_tiles) are hand-written asm and stay so.
- **Persistence** — `src/cityfile.c` (city save/load: the flat 0x6a70-byte .CTY/.PSN
  scatter/gather via cityfile_table, the file selector, and scenario loading).
- **Census + scenario scoring** — `src/evaluation.c` (calc_city_pop / city class,
  unemployment, fire rate, demand fraction, and the per-scenario win/lose check).
- **Trend-graph history** — `src/history.c` (update_history_10yr / update_history_120yr scroll
  the six trend series and take a census sample; compute_history_scale rescans both windows for
  the plot maxima).  These are frameless C (void, no args -> no LINK frame); the plotting is asm.
- **Boot / scheduler** — `src/boot.c` (main, gem_init, app_shutdown, start_new_city,
  run_title_screen + mainloop) and
  `src/scheduler.c` (the cooperative VBL green-thread kernel: task_create/park/yield/
  activate/resume/sched_timer, sim_request_pause, the VBL-handler install/SP-snapshot helpers,
  and the management core task_scheduler/task_init/task_vbl_tick/task_shutdown/
  task_current_task_index).  Only the register/SP context-switch capture (CAPTURED_SP, inside
  task_yield/task_resume) is genuinely asm.
- **Audio** — `src/sound.c` (the play_sfx/play_sound/sound_stop C wrappers, Super-mode
  bracketed) over `src/asm/sound.s` (the David Whittaker YM2149 3-voice driver, 16 asm
  functions).
- **Copy protection** — `src/protection.c` (the manual-lookup "population of city X"
  documentation check + the keystream cipher that regenerates the answer table).
- **Tool / build** — `src/build.c` (do_tool - the central place-a-tile handler over the
  TOOL_INFO descriptors - do_bulldoze, drop_service_effect, destroy_tile_at,
  ask_power_plant_type, put_rubble, connect_zone_borders, get_zone_size / origin, adjust_rog).
- **Messages / notices** — `src/messages.c` (the message setters, show_notice, and
  send_messages - the ticker + priority-ordered notice-queue dispatcher).
- **Trend-graph, disaster, traffic and overlay C** (frameless, no LINK frame): `src/history.c`
  (census-history scroll/scale), disaster tile handlers in `src/disasters.c` (do_fire, do_flood,
  do_rad_tile, make_meltdown), traffic-routing helpers in `src/traffic.c` (push_pos, pull_pos,
  find_perimeter_road, drive_done), road/rail tile handlers in `src/mapscan.c` (do_road, do_rail),
  `src/overlays.c` (crime_scan + the police/pollution/fire/generic coverage box-smoothers),
  church/hospital handler in `src/special_zones.c` (do_service_zone), city_evaluation +
  calc_city_value in `src/evaluation.c`, and `src/sim_init.c` (reset_sim_state, sim_init_newcity,
  sim_init_loadcity).
- **Assembly modules** (`src/asm/*.s`) hold the genuinely hand-written 68000 code:
  `connect.s` (the whole connect_tile build/bulldoze/funds subsystem, incl. neutralize_road),
  `sound.s` (the YM2149 driver), and `geom.s` (rect_equal - a leaf that could be C but is asm).
  Plus the register/SP context-switch capture inline in scheduler.c.  Essentially all
  application C is now reconstructed; the remainder is these hand-asm cores and the GEMFAST/dLibs
  libraries (to be replaced by their original sources, not reconstructed).
- **The no-LINK rule has exceptions.** A missing `link.w A6` does NOT by itself mean assembly:
  Sozobon omits the frame for a function that takes no parameters and returns no value, for a
  simple leaf that reads its args SP-relative, and for a function whose only locals are register
  variables (it opens with `movem`).  Such functions are C and are reconstructed normally;
  `recon/ghidra_to_gas.py` keeps the explicit `C_NO_LINK` allowlist and warns if you feed it
  one, so they are not emitted as asm by mistake.
  (This retired the former `history.s`/`zones.s`/`eval.s`/`problems.s`/`sprites.s` listings.)
- Fixed several Ghidra mislabels along the way: census R/C/I sectors; `g_pollution_ramp`
  vs `g_pollution_average`; the MSG enum's 20 negative notice ids; the `connect_tile`
  dispatch, which the decompiler had keyed on `lay_doze`'s return instead of the command;
  `g_tax_rate_accum` (a second global mislabeled `g_tax_fund`); and the
  `format_dollars`/`format_int_rjust` prototypes (dest buffer is arg 1, not the value).

## Library provenance (identified & source-matched)
- crt0 + string/mem + long-math = **dLibs 1.2** (Sozobon, Johann Ruegg)
- FFP float = **FPLIB 2.0** (David Brooks) — `fp_add`/`fp_mul`/… in `30_gem_fp_lib`
- AES/VDI bindings = **GEMFAST 1.2** (Ian Lepore)
These should be replaced by their original sources, not reconstructed.

## Next phases (see the session plan)
- P2 data segment (sprites/tiles/palettes/OBJECT trees as C initializers — see
  `extract_artwork.py`), P3 hand-asm modules (blitters, sound driver, the 3 libs),
  P4 clean the C per module (undefined→types, structured control flow, int=16-bit),
  P5 toolchain + Hatari verify.
