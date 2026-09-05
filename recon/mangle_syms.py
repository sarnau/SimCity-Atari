#!/usr/bin/env python3
"""mangle_syms.py - give the reconstruction's symbols unique <=8-char names for the Sozobon link.

Sozobon's object format truncates every symbol to 8 chars INCLUDING the leading `_`, so any two
reconstruction symbols that share a 7-significant-char prefix (`sound_silence_super` vs `sound_stop`
-> both `_sound_s`) collapse to one address in the linker and silently misdirect calls (this is the
runtime `sound_stop()`-recurses-forever crash, and the ~468 `Double def` link warnings).

Fix: a build-time rename.  We collect every symbol the reconstruction DEFINES (functions + file-scope
globals in src/*.c, plus the hand-asm exports in src/asm/*.s) - never the dLibs/GEMFAST/FFP archive
symbols we only *call* - group them by their 8-char truncation, and for each colliding group keep one
name and rename the rest to a unique `Q<hex>` (which no real symbol or archive symbol starts with).
The SAME deterministic map is applied to the staged C (gen_atari_build.py) and to the translated asm
units ASMJAS.S / SNDREG.S (link.sh), so a C call and its asm target stay in agreement.

Only staged build copies are touched; the readable src/ tree keeps its real names.
"""
import os, re, glob

ROOT = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
KW = set("if else for while switch return do sizeof case default typedef struct union enum static "
         "extern const volatile register goto break continue unsigned signed void char short int "
         "long float double".split())

def _collect():
    """the reconstruction's defined symbols, split into (callable, all).

    callable = functions + hand-asm exports (a collision here MISDIRECTS A CALL -> wild jump).
    all      = callable + file-scope data globals."""
    callable_, data = set(), set()
    for f in glob.glob(os.path.join(ROOT, "src", "*.c")):
        for l in open(f):
            if l[:1] in (' ', '\t', '\n', '#', '/', '*', '{', '}'):   # not a column-0 definition
                continue
            m = re.match(r'[A-Za-z_][\w ]*?[ \t\*]([a-z_]\w+)\s*\(', l)        # RET name(  (function)
            if m and m.group(1) not in KW:
                callable_.add(m.group(1)); continue
            m = re.match(r'(?:[A-Za-z_]\w*[\s\*]+)+([a-z_]\w+)\s*(?:\[|=|;)', l)  # global object
            if m and m.group(1) not in KW:
                data.add(m.group(1))
    for f in glob.glob(os.path.join(ROOT, "src", "asm", "*.s")):
        for l in open(f):
            m = re.match(r'\s*\.globl\s+(\w+)', l)
            if m:
                callable_.add(m.group(1).lstrip('_'))
    # The sound driver is not translated for the link: gen_sound.py emits it as a verbatim
    # dc.b region with a label at each entry point.  Those labels are symbols the link defines
    # like any other, so they belong in the collision groups - without them the mangler cannot
    # see, for instance, that snd_voice0_active and snd_voice_table are both `_snd_voi`.
    try:
        import importlib.util
        _spec = importlib.util.spec_from_file_location(
            "gen_sound_entries", os.path.join(ROOT, "recon", "gen_sound.py"))
        _m = importlib.util.module_from_spec(_spec)
        _spec.loader.exec_module(_m)
        callable_.update(_m.ENTRIES.values())
    except Exception:
        pass
    return callable_, callable_ | data

# Sozobon LD's symbol table is a hard 1000-entry array (`cmpi.w #1000,<count>` in LD.TTP; its
# siblings are 100 objects / 200 skip / 60 files).  Every symbol we de-collide adds one entry,
# so the budget is counted in SYMBOLS, not groups - a 6-symbol group costs 5, a pair costs 1.
# 267 total mangles links; 268 overflows (measured).  Keep a small safety margin.
TOTAL_MANGLE_BUDGET = 400

# Data groups whose merge is KNOWN to corrupt live state get de-collided first, by explicit
# key (the budget is tiny, so the order is hand-curated for the boot->title-screen path):
#   _task_st  task_stack_top+limit merged -> task stacks carved from _break, ON TOP OF THE HEAP
#   _g_curre  g_current_task (the scheduler's current-TCB pointer!) merged with notice/tool
#   _g_task_  g_task_quit merged with g_task_old_vbl/conterm (scheduler exit flag)
#   _g_main_  g_main_task_id merged with g_main_win_title
#   _g_sim_r  g_sim_rng (asm-updated RNG state) merged with g_sim_reset_flag
#   _g_windo  g_window_table (the WINDOW[4] table refresh walks!) merged with window0_tree
#   the rest: window titles/trees, title dialog state, blit base, cursor box, city/census, clip
#   _g_river  river walk: dir + dir2 + start_x + start_y in ONE cell -> generate_terrain never
#             terminates (the New City hang); _river_m/_river_s merge the dx/dy delta TABLES
#   _title_s  title_screen_palette + _pixels (20KB artwork) + _userblk + _mfdb/_param all one
#             address -> Setpallete() gets garbage and the title art cannot draw (black screen)
_CRITICAL_GROUPS = ('_task_st', '_g_curre', '_g_task_', '_g_main_', '_g_sim_r', '_g_windo',
                    '_g_river', '_river_m', '_river_s', '_g_map_t', '_title_s',
                    '_g_win2_', '_graph_w', '_g_dialo', '_g_draw_', '_g_curso', '_g_city_',
                    '_g_censu', '_g_clip_', '_g_ev_mo')
_PRIORITY_PREFIXES = ('_task_', '_g_', '_gl_', '_wind', '_win_', '_sim_', '_snd', '_sound',
                      '_blit', '_plane', '_map_', '_dlg', '_tree', '_menu')


# Archive members the link does NOT pull, because src/asm supplies their routines instead.
# Their symbol names are ours to use: seeding the collision groups with them would rename our
# fpltof/fpftol to _Qnnn, and the compiler emits calls to those names literally.
NOT_LINKED = {"fpconv.o"}

def _library_keys():
    """the 8-char linker keys every symbol in the linked archives occupies"""
    import struct
    keys = set()
    try:
        import extract_lib
    except ImportError:
        return keys
    for rel in ("tools/sozobon/LIB/DLIBS.A", "tools/sozobon/LIB/LIBM.A",
                "tools/sozobon/GEMFST12/LIB/AESFAST.A",
                "tools/sozobon/GEMFST12/LIB/VDIFAST.A"):
        path = os.path.join(ROOT, rel)
        if not os.path.exists(path):
            continue
        for _m, body in extract_lib.members(path):
            if _m in NOT_LINKED:
                continue        # we supply this member ourselves - see NOT_LINKED
            try:
                _, t2, d2, _b, s2 = struct.unpack(">HIIII", body[:18])
            except Exception:
                continue
            sym = body[28 + t2 + d2:28 + t2 + d2 + s2]
            for i in range(0, len(sym) - 13, 14):
                e = sym[i:i + 14]
                typ = struct.unpack(">H", e[8:10])[0]
                if (typ & 0x8000) and not (typ & 0x0800):
                    keys.add(e[:8].rstrip(b"\0").decode("latin1"))
    return keys


def build_map():
    """{full name -> unique <=8-char mangled name}.  Deterministic.

    Two classes of 8-char collision, both real bugs:
      callable groups - a merged function symbol MISDIRECTS CALLS (the sound_stop recursion);
      data groups     - merged globals SHARE STORAGE (task_stack_top/limit merged = task stacks
                        carved from the heap; g_main_task_id merged with g_main_win_title; ...).
    All callable groups are de-collided; data groups are de-collided in priority order up to
    DATA_GROUP_BUDGET (LD's symbol table caps how many extra distinct names the link can hold).
    Callers must use the default configuration so gen_atari_build.py (C) and link.sh (asm)
    produce the SAME map."""
    from collections import defaultdict
    callable_, allsym = _collect()
    groups = defaultdict(list)
    for n in allsym:
        groups[('_' + n)[:8]].append(n)        # linker key: '_'+name truncated to 8 chars
    # The LIBRARIES are in the link too, so an 8-char slot one of THEIR symbols occupies is
    # just as taken as one of ours.  graf_movebox and GEM Fast's graf_mouse are both
    # "_graf_mo"; with nothing in our own tree to collide with, graf_movebox kept the plain
    # name and LD reported a double definition against the archive.  Seed the groups with the
    # library symbols - as a name that can never be chosen, so ours is the one renamed.
    for key in _library_keys():
        if key in groups and not any(x in callable_ for x in groups[key]):
            continue                            # data group: leave the priority logic alone
        groups[key].insert(0, "\x00lib")
    mp, n = {}, 0
    data_groups = []
    for key in sorted(groups):
        names = sorted(groups[key])
        if len(names) < 2:
            continue                            # unique already
        if any(x in callable_ for x in names):
            for nm in names[1:]:                # keep names[0]; rename the rest
                mp[nm] = "Q%03x" % n; n += 1
        else:
            data_groups.append((key, names))
    # data<->data groups: known-critical prefixes first, then the rest, up to the budget
    def prio(item):
        key, _ = item
        if key in _CRITICAL_GROUPS:
            return (0, _CRITICAL_GROUPS.index(key), key)
        for i, p in enumerate(_PRIORITY_PREFIXES):
            if key.startswith(p):
                return (1, i, key)
        return (2, 0, key)
    data_groups.sort(key=prio)
    # spend the remaining symbol budget in priority order; a group costs len(names)-1 entries.
    # Skip (don't stop at) a group too big for what's left, so cheap high-value pairs still fit.
    for key, names in data_groups:
        cost = len(names) - 1
        if len(mp) + cost > TOTAL_MANGLE_BUDGET:
            continue
        for nm in names[1:]:                    # keep names[0]; rename the rest
            mp[nm] = "Q%03x" % n; n += 1
    return mp

STATIC_FN = re.compile(r'^static(\s+[A-Za-z_][\w \t]*[ \t\*]\**\w+\s*\([\w\s,]*\)\s*)$',
                       re.M)


def unstatic_functions(text):
    """drop `static` from function definitions.

    hcc emits no symbol for a static function, so its bytes fall inside the
    extent the measure computes for whichever function precedes it - the
    preceding function then reads as far longer than the original and scores
    near zero for reasons that have nothing to do with its code.  Linkage does
    not change the generated instructions, only the symbol table, so the
    staged copy makes them global and the bounds come out right.  Static
    *variables* are untouched: this only matches a definition whose parameter
    list is followed by end-of-line, i.e. K&R.
    """
    return STATIC_FN.sub(lambda m: m.group(1).lstrip(), text)


def apply_c(text, mp):
    """rewrite C identifiers (bare names) to their mangled form."""
    text = unstatic_functions(text)
    if not mp:
        return text
    rx = re.compile(r'\b(' + '|'.join(re.escape(k) for k in sorted(mp, key=len, reverse=True)) + r')\b')
    return rx.sub(lambda m: mp[m.group(1)], text)

def apply_asm(text, mp):
    """rewrite `_name` asm symbols (defs and refs) to `_mangled`."""
    if not mp:
        return text
    rx = re.compile(r'(?<![\w.])_(' + '|'.join(re.escape(k) for k in sorted(mp, key=len, reverse=True)) + r')\b')
    return rx.sub(lambda m: '_' + mp[m.group(1)], text)

if __name__ == "__main__":
    mp = build_map()
    print("mangling %d colliding symbols across %d collision groups" %
          (len(mp), len(set(('_'+k)[:8] for k in mp))))
    for k in list(sorted(mp))[:12]:
        print("  %-24s -> %s" % (k, mp[k]))
