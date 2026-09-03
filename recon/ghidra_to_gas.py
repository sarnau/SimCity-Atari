#!/usr/bin/env python3
"""Convert Ghidra disassembly of hand-asm routines into GNU-as (m68k) Motorola syntax,
in the '| ---- name @ addr (N bytes) ----' block format that recon/verify_asm.py checks.

Ghidra already prints operands in src,dest order (like Motorola), so this mostly rewrites
tokens: registers -> %-prefixed lowercase, size suffixes off registers, immediates get '#',
(disp,An,Xn) -> disp(An,Xn.w), absolute (0xADDR).l -> the global's name, and intra-routine
branch targets -> local Lxxxxx labels (targets elsewhere -> the symbol at that address).

The original assembler emitted immediate-EA forms of and/cmp/sub (0xC.3C/0x7C, 0xB.., 0x9..)
where GNU as emits canonical andi/cmpi/subi; those are detected from the opcode and emitted as
raw .word so the bytes match.  Output still needs a human pass for comments/label names, and a
verify_asm.py run to confirm byte-exactness.

Usage: python3 recon/ghidra_to_gas.py <func> [<func> ...]
"""
import urllib.request, json, re, sys, subprocess, tempfile, os

B = "http://127.0.0.1:8089"
def get(ep): return urllib.request.urlopen(B + "/" + ep, timeout=60).read().decode()

funcs, globs = {}, {}
for l in get("list_functions?limit=8000").splitlines():
    m = re.match(r"(\w+) at ([0-9a-fA-F]+)", l.strip())
    if m: funcs[int(m.group(2), 16)] = m.group(1)
for l in get("list_globals?limit=20000").splitlines():
    m = re.search(r"(\w+) @ ([0-9a-fA-F]{5,8})", l)
    if m: globs.setdefault(int(m.group(2), 16), m.group(1))

def sym(a):
    if a in funcs: return funcs[a]
    if a in globs: return globs[a]
    for base in sorted(globs):
        if base < a < base + 0x400 and globs[base]:
            return "%s+0x%x" % (globs[base], a - base)
    return None

def bytes_at(a, n):
    return bytes.fromhex(json.loads(get("read_memory?address=0x%x&length=%d" % (a, n)))["hex"])

def insn_len(addr):
    """byte length of the single instruction at addr, via a linear objdump (no branch follow)."""
    raw = bytes_at(addr, 12)
    with tempfile.NamedTemporaryFile(suffix=".bin", delete=False) as f:
        f.write(raw); path = f.name
    try:
        out = subprocess.run(["m68k-elf-objdump", "-b", "binary", "-m", "m68k:68000", "-D", path],
                             capture_output=True, text=True).stdout
    finally:
        os.unlink(path)
    offs = [int(m.group(1), 16) for m in re.finditer(r'^\s*([0-9a-f]+):', out, re.M)]
    return offs[1] - offs[0] if len(offs) > 1 else 2

REG = re.compile(r'\b([AD])(\d)[wbl]?\b')
def reg(t):
    t = re.sub(r'\bSP\b', '%a7', t)
    t = re.sub(r'\bPC\b', '%pc', t)
    t = re.sub(r'\b(SR|CCR|USP|VBR|SFC|DFC)\b', lambda m: '%' + m.group(1).lower(), t)
    return REG.sub(lambda m: '%' + m.group(1).lower() + m.group(2), t)

def movem_list(s):                     # "{  A6 A5 A4 D7 D6 D3}" -> "%d3/%d6-%d7/%a4-%a6"
    regs = re.findall(r'[AD]\d', s)
    idx = sorted(('d' if r[0] == 'D' else 'a', int(r[1])) for r in regs)
    nums = {'d': sorted(n for k, n in idx if k == 'd'),
            'a': sorted(n for k, n in idx if k == 'a')}
    parts = []
    for k in ('d', 'a'):
        ns = nums[k]; i = 0
        while i < len(ns):
            j = i
            while j + 1 < len(ns) and ns[j + 1] == ns[j] + 1: j += 1
            parts.append("%%%s%d" % (k, ns[i]) if i == j else "%%%s%d-%%%s%d" % (k, ns[i], k, ns[j]))
            i = j + 1
    return "/".join(parts)

def conv_operand(op, lo, hi):
    op = op.strip()
    m = re.match(r'\{(.*)\}$', op)                      # movem register list
    if m: return movem_list(op)
    # absolute (0xADDR).l/.w  -> symbol
    m = re.match(r'\(0x([0-9a-fA-F]{5,8})\)(\.[wl])$', op)
    if m:
        s = sym(int(m.group(1), 16))
        return s if s else op
    # displacement/indexed: (d,An[,Xn*scale]).  Ghidra prints the index register's size ONLY
    # when it is a word ("A4w*0x1"); no letter means a long index, and the two encode
    # different extension words - assuming .w silently corrupts every long-indexed operand.
    m = re.match(r'\((-?0x[0-9a-fA-F]+),(SP|PC|[AD]\d)[wbl]?(?:,([AD]\d)([wbl]?)\*0x1)?\)$', op)
    if m:
        d, an, xn, xsz = m.group(1), m.group(2), m.group(3), m.group(4)
        base = reg(an)
        if not xn:
            # A displacement of zero still occupies an extension word - "move.l a1,(0,a0)" is
            # 2149 0000, four bytes - but gas folds 0(a0) to the two-byte (a0).  Ghidra keeps
            # the two apart (it prints "(A0)" for the register-indirect form), so where it
            # gives an explicit zero, force the displacement form with a ".w" on it.
            if int(d, 16) == 0:
                return "0.w(%s)" % base
            return "%s(%s)" % (d, base)
        return "%s(%s,%s.%s)" % (d, base, reg(xn), 'w' if xsz == 'w' else 'l')
    # predecrement / postincrement / indirect
    m = re.match(r'(-?)\((SP|PC|[AD]\d)\)(\+?)$', op)
    if m:
        return "%s(%s)%s" % (m.group(1), reg(m.group(2)), m.group(3))
    # immediate #value - an address-sized immediate that lands EXACTLY on a known symbol is
    # `movea.l #g_power_map,%a3` and must be emitted by name, or the link cannot relocate it.
    # Exact match only: sym()'s "nearest global + offset" fallback would happily turn a bit
    # pattern like #0x3f3f3f3f (a checkerboard seed in render.s) into arithmetic on a global.
    if op.startswith('#'):
        m = re.match(r'#(0x[0-9a-fA-F]{5,8})$', op)
        if m:
            v = int(m.group(1), 16)
            s = funcs.get(v) or globs.get(v)
            if s:
                return "#" + s
        return op
    # bare register / control register (SR, CCR, ...) / number left as-is
    return reg(op)

QUICK = {'moveq', 'addq', 'subq', 'asl', 'asr', 'lsl', 'lsr', 'rol', 'ror', 'roxl', 'roxr',
         'bset', 'bclr', 'btst', 'bchg', 'trap', 'stop'}
BRANCH = re.compile(r'^(b\w+|dbf|db\w+|jmp|jsr|bsr|pea)(\.\w)?$')

# Functions that LACK a LINK frame but are still C, not assembly: Sozobon omits the frame for a
# no-arg/void function, a leaf that reads its args SP-relative, or one whose only locals are
# register variables (opens with movem).  These belong in .c modules - converting one to asm is
# almost certainly a mistake, so warn.  (draw_line is the converse: a LINK frame but genuine
# hand-asm with a self-modifying combine op - so a LINK frame is only a hint, hence a warning.)
#
# The power-grid block (do_power_scan / push_power_stack / set_power_bit / check_power /
# get_power_bit, 0x38910-0x38be2) used to be listed here and is NOT: it sets and tests the
# g_power_map bits with bset/btst on a register bit number, keeps live pointers in a1/a2 and
# saves them around a jsr, and uses a4/a5/a6 as variables.  None of that is reachable through
# hcc + top123, so it lives in src/asm/power.s.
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
    "do_sim_init", "main_task", "sim_control",
    "task_current_task_index", "task_vbl_tick", "task_scheduler", "task_init", "task_shutdown",
    "do_explosion", "do_tornado_sprite", "do_monster_sprite", "update_helicopter",
    "update_airplane", "spawn_ship", "make_tornado", "make_air_crash", "dist_to_sprite",
    "gen_airport_sprites", "draw_sprite_map_markers",
    "announce_city_growth", "eval_vote", "calc_traffic_average", "calc_com_rate",
    "smooth_police_effect", "decay_traffic",
    "generate_terrain", "make_island", "set_river_start", "do_rivers", "do_big_river",
    "do_small_river", "plot_big_river", "plot_small_river", "do_trees",
    "map_scan", "do_disasters", "make_fire", "start_fire", "traffic_scan",
    "set_road_traffic_tile",
    "sim_request_newcity", "sim_request_loadcity", "redraw_all_windows", "init_map_pointers",
    "random_init", "save_misc_state", "load_misc_state", "confirm_save", "do_pending_budget",
    "sim_task", "tick_status_messages", "move_objects", "update_win_name2",
}

IMM_EA_FAM = {'and': 0xC000, 'or': 0x8000, 'add': 0xD000, 'sub': 0x9000, 'cmp': 0xB000}
def is_imm_ea(op0, raw):
    """and/or/add/sub/cmp with EA=immediate (mode 7 reg 4) and a Dn destination: the original
    assembler emitted this non-canonical form where GNU as emits andi/ori/addi/subi/cmpi."""
    key = op0.split('.')[0]
    if key not in IMM_EA_FAM or not raw: return False
    w = (raw[0] << 8) | raw[1]
    return ((w & 0xF000) == IMM_EA_FAM[key] and ((w >> 6) & 7) in (0, 1, 2)
            and (w & 0x003F) == 0x003C)

def emit(addr):
    rows = []
    for l in get("disassemble_function?address=0x%x" % addr).splitlines():
        a, ins = l.split(": ", 1)
        rows.append([int(a, 16), ins.strip()])
    lo, hi = rows[0][0], rows[-1][0]
    end = hi + insn_len(hi)                # exact end of the last instruction
    ends = [rows[i + 1][0] for i in range(len(rows) - 1)] + [end]
    raw = bytes_at(lo, end - lo)
    targets = set()
    for a, ins in rows:
        for h in re.findall(r'0x([0-9a-fA-F]{5,8})', ins):
            v = int(h, 16)
            if lo <= v <= hi: targets.add(v)
    out = []
    for i, (a, ins) in enumerate(rows):
        note = ""                                  # Ghidra inline ';' comment -> gas '|' comment
        if " ; " in ins:
            ins, c = ins.split(" ; ", 1)
            ins = ins.strip(); note = "\t| " + c
        parts = ins.split(None, 1)
        mnem = parts[0]
        args = parts[1] if len(parts) > 1 else ""
        ilen = ends[i] - a
        ibytes = raw[a - lo:a - lo + ilen]
        lbl = ("L%05x:" % a) if a in targets and a != lo else ""
        if is_imm_ea(mnem, ibytes):
            words = ", ".join("0x%02x%02x" % (ibytes[k], ibytes[k + 1]) for k in range(0, len(ibytes), 2))
            out.append("%-8s .word\t%s\t| %s %s%s" % (lbl, words, mnem, reg(args), note))
            continue
        argl = [x for x in re.split(r',(?![^(]*\))', args)] if args else []
        newargs = []
        for j, op in enumerate(argl):
            op = op.strip()
            # Ghidra writes a call target as "0x00031b16.l" - the size suffix has to be
            # allowed here or the operand falls through unsymbolised and the link breaks.
            mt = BRANCH.match(mnem) and re.match(r'(0x[0-9a-fA-F]+)(?:\.[wl])?$', op)
            if mt:
                v = int(mt.group(1), 16)
                if lo <= v <= hi:
                    newargs.append("L%05x" % v)
                else:
                    s = sym(v) or op
                    # jmp/jsr to a symbol that ends up in the SAME assembly unit: gas would
                    # pick the shorter (d16,pc) form (0x4efa/0x4eba) where the original used
                    # absolute long (0x4ef9/0x4eb9).  A ".l" on the operand forces it, and
                    # the two differ by exactly one byte - which is how this was found.
                    if (mnem.split('.')[0] in ('jmp', 'jsr') and len(ibytes) >= 2
                            and (ibytes[0] << 8 | ibytes[1]) in (0x4ef9, 0x4eb9)
                            and not s.startswith('0x')):
                        s += ".l"
                    newargs.append(s)
            elif re.match(r'-?0x[0-9a-fA-F]+$', op) and (mnem.split('.')[0] in QUICK or (mnem.startswith('link'))):
                newargs.append("#" + op)                # quick-op immediate needs '#'
            else:
                newargs.append(conv_operand(op, lo, hi))
        out.append("%-8s %s\t%s%s" % (lbl, mnem, ",".join(newargs), note))
    fn = funcs.get(lo, "sub_%x" % lo)
    size = ends[-1] - lo
    hdr = "\n| ---- %s @ 0x%x (%d bytes) ----\n\t.globl\t%s\n%s:" % (fn, lo, size, fn, fn)
    return hdr + "\n" + "\n".join(out)

if __name__ == "__main__":
    for n in " ".join(sys.argv[1:]).split():
        addr = next((a for a, f in funcs.items() if f == n), None)
        if addr is None:
            print("| MISSING %s" % n); continue
        lines = get("disassemble_function?address=0x%x" % addr).splitlines()
        if not lines:
            # Ghidra has the symbol but no instructions there - a data thunk, or a body it
            # never disassembled.  Say so and carry on rather than dying mid-batch.
            sys.stderr.write("SKIP: %s has no disassembly at 0x%x\n" % (n, addr))
            print("| SKIPPED %s @ 0x%x - no disassembly" % (n, addr))
            continue
        first = lines[0]
        if n in C_NO_LINK:
            sys.stderr.write("WARN: %s is a known no-LINK C function - reconstruct it as C, not asm.\n" % n)
        elif first.split(": ", 1)[1].strip().lower().startswith("link"):
            sys.stderr.write("WARN: %s opens with a LINK frame - likely C, not asm (unless a "
                             "self-modifying leaf like draw_line).\n" % n)
        print(emit(addr))
