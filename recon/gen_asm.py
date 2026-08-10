#!/usr/bin/env python3
"""Emit symbolic 68000 assembly (.s) for hand-written (no-LINK) functions.

Track-B rule: functions whose first instruction is not `link.w A6,#-N` are
hand-written 68000 assembly (see feedback-asm-no-link). They stay as assembly,
never reconstructed as C. This tool pulls the Ghidra disassembly and substitutes
absolute addresses with global / function / local-label names for readability.
"""
import urllib.request, re, sys, os
B = "http://127.0.0.1:8089"
def get(ep): return urllib.request.urlopen(B+"/"+ep, timeout=60).read().decode()

# --- symbol tables -----------------------------------------------------------
funcs, globs = {}, {}
for l in get("list_functions?limit=8000").splitlines():
    m = re.match(r"(\w+) at ([0-9a-fA-F]+)", l.strip())
    if m: funcs[int(m.group(2),16)] = m.group(1)
for l in get("list_globals?limit=20000").splitlines():
    m = re.search(r"(\w+) @ ([0-9a-fA-F]{5,8})", l)
    if m: globs[int(m.group(2),16)] = m.group(1)

def sym(a):                       # address -> best symbol name (+offset)
    if a in funcs: return funcs[a]
    if a in globs: return globs[a]
    for base in sorted(globs):    # inside a known global (array/struct)?
        if base < a < base+0x400 and globs[base]:
            return "%s+0x%x" % (globs[base], a-base)
    return None

# Functions that lack a LINK frame but are still C, NOT assembly.  Sozobon omits the frame
# when a function takes no parameters and returns no value, for a simple leaf that reads its
# args straight off the stack (SP-relative), and when a function's only locals are register
# variables (it opens with movem instead).  These live in their .c modules, not here.
# (See feedback-asm-no-link.)
C_NO_LINK = {
    "in_map_bounds", "res_zone_pop", "eval_land_value", "eval_problems", "vote_problems",
    "draw_all_sprites", "update_history_10yr", "update_history_120yr", "compute_history_scale",
    "init_rci_demand", "calc_rci_percent", "calc_rci_bar_fractions", "init_funding_levels",
    "push_pos", "pull_pos", "find_perimeter_road", "drive_done",
    "do_rad_tile", "make_meltdown", "do_fire", "do_flood",
    "smooth_police_map", "smooth_pollution_map", "crime_scan",
    "do_service_zone", "do_road", "do_rail", "smooth_map", "smooth_coverage_map",
    "city_evaluation", "calc_city_value", "reset_sim_state",
    "sim_init_newcity", "sim_init_loadcity",
    "eval_init", "flush_pending_message", "clear_messages", "restore_message",
    "refresh_notice_window",
    "reset_main_window", "update_win_name", "refresh_map_window", "refresh_graph_window",
    "erase_map_view_box", "erase_editor_cursor_box",
    "init_power_scan", "init_scenario", "sim_reset_counters", "smooth_map2", "pack_misc_state",
    "do_sim_init", "main_task", "sim_control", "pop_density_scan",
    "task_current_task_index", "task_vbl_tick", "task_scheduler", "task_init", "task_shutdown",
    "do_explosion", "do_tornado_sprite", "do_monster_sprite", "update_helicopter",
    "update_airplane", "spawn_ship", "make_tornado", "make_air_crash", "dist_to_sprite",
    "gen_airport_sprites", "draw_sprite_map_markers",
    "announce_city_growth", "eval_vote", "calc_traffic_average", "calc_com_rate",
    "smooth_police_effect", "decay_traffic",
    "generate_terrain", "make_island", "set_river_start", "do_rivers", "do_big_river",
    "do_small_river", "plot_big_river", "plot_small_river", "do_trees",
    "map_scan", "do_disasters", "make_fire", "start_fire", "traffic_scan",
    "push_power_stack", "set_power_bit", "check_power", "get_power_bit", "set_road_traffic_tile",
    "sim_request_newcity", "sim_request_loadcity", "redraw_all_windows", "init_map_pointers",
    "random_init", "save_misc_state", "load_misc_state", "confirm_save", "do_pending_budget",
    "sim_task", "tick_status_messages", "move_objects", "update_win_name2",
    # NB: rect_equal is genuine hand asm (a leaf that could be C but isn't) - kept in geom.s.
}

def is_asm(addr):
    if funcs.get(addr) in C_NO_LINK:
        return False
    d = get("disassemble_function?address=0x%x" % addr).splitlines()
    return bool(d) and not d[0].split(": ",1)[1].strip().lower().startswith("link")

def emit(addr):
    d = get("disassemble_function?address=0x%x" % addr).splitlines()
    rows = []
    targets = set()
    for l in d:
        a_s, ins = l.split(": ",1)
        rows.append((int(a_s,16), ins.strip()))
    lo = rows[0][0]; hi = rows[-1][0]
    # collect intra-function branch targets for local labels
    for a,ins in rows:
        for h in re.findall(r"0x([0-9a-fA-F]{4,8})", ins):
            v=int(h,16)
            if lo <= v <= hi: targets.add(v)
    def subst(ins):
        # absolute data refs  (0xADDR).l / (0xADDR).w
        def repl_abs(m):
            v=int(m.group(1),16); s=sym(v)
            return ("(%s)"%s)+m.group(2) if s else m.group(0)
        ins = re.sub(r"\(0x([0-9a-fA-F]{5,8})\)(\.[wl])", repl_abs, ins)
        # branch / jump / immediate address operands (5+ hex digits = address, not a small const)
        def repl_tok(m):
            v=int(m.group(1),16)
            if lo <= v <= hi: return "L%05x"%v
            s=sym(v)
            return s if s else m.group(0)
        ins = re.sub(r"0x([0-9a-fA-F]{5,8})", repl_tok, ins)
        return ins
    out=[]
    fn=funcs.get(lo,"sub_%x"%lo)
    for a,ins in rows:
        lbl = ("L%05x:"%a) if a in targets and a!=lo else ""
        out.append("%-8s %s" % (lbl, subst(ins)))
    return fn, "\n".join(out)

def listing(n):
    addr = next((a for a,fn in funcs.items() if fn==n), None)
    if addr is None: return "; MISSING %s\n"%n
    if not is_asm(addr): return "; SKIP %s @ 0x%x is a C function (has LINK)\n"%(n,addr)
    fn,body = emit(addr)
    return "\n* ---- %s @ 0x%x ----\n%s:\n%s\n" % (n,addr,fn,body)

if __name__ == "__main__":
    for n in sys.argv[1:]:
        sys.stdout.write(listing(n))
