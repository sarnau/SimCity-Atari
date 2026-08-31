#!/usr/bin/env python3
"""gen_inject.py - generate Hatari breakpoint files that drive the game PAST input waits,
so the headless runtime-debug loop (tools/hatari/run.sh shot) can progress without a user.

The title screen (and other GEM dialogs) block in form_do() waiting for a mouse click on an
invisible-hotspot button - unreachable headless.  Instead of synthesizing mouse events (fragile:
window scaling, timing), we make the *call site* return the wanted object index: a one-shot
breakpoint ON the jsr to form_do sets d0=<object> and pc=<return address>, skipping the call
entirely (no stack fixup needed - the jsr never executes; the caller's arg cleanup still runs).

Call sites are located by decoding the CURRENT linked binary (they shift every relink):
function start from the LD map + NM (via mapcrash), then the Nth `jsr abs.l` (0x4eb9) in the
function - the source call order is stable per function.

Actions:
  newcity   run_title_screen: force form_do -> 1  (the New City hotspot; 2=Load, 3=Scenario)

Usage:  PARSE=$(python3 recon/gen_inject.py newcity)  tools/hatari/run.sh recon shot
        (prints the bp-file path for run.sh's PARSE hook; files land in build/hatari/inject/)
"""
import os, re, sys, struct

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mapcrash as M
import mangle_syms

REPO = os.path.normpath(os.path.join(os.path.dirname(__file__), ".."))
OUT = os.path.join(REPO, "build", "hatari", "inject")
PRG = os.path.join(REPO, "build", "link", "c", "SIMCITY.PRG")
MANGLE = mangle_syms.build_map()

def soz(name):
    """the linker's 8-char key for a (possibly mangled) source symbol"""
    return ('_' + MANGLE.get(name, name))[:8]

def fn_addr(obj, name):
    """runtime address of `name` (a function in object `obj`) in the current link"""
    key = soz(name)
    for oname, ooff, osize in M.ld_map():
        if oname != obj:
            continue
        for off, s in M.nm(obj if obj.endswith('.O') else obj + '.O'):
            if s == key:
                return M.LOAD_BASE + ooff + off
    sys.exit("gen_inject: %s not found in %s (run `make link` first?)" % (name, obj))

def nth_jsr(fn_rt, n, span=0x200):
    """call-site + resume address of the n-th (0-based) `jsr abs.l` in the function"""
    d = open(PRG, 'rb').read()
    raw = d[28 + (fn_rt - M.LOAD_BASE): 28 + (fn_rt - M.LOAD_BASE) + span]
    hits = [i for i in range(0, len(raw) - 1) if raw[i:i+2] == b'\x4e\xb9' and i % 2 == 0]
    if n >= len(hits):
        sys.exit("gen_inject: only %d jsr's found, wanted #%d" % (len(hits), n))
    off = hits[n]
    target = struct.unpack('>I', raw[off+2:off+6])[0] + M.LOAD_BASE
    return fn_rt + off, fn_rt + off + 6, target

def emit(name, lines_bp, files):
    os.makedirs(OUT, exist_ok=True)
    for fname, text in files.items():
        open(os.path.join(OUT, fname), 'w').write(text)
    bp = os.path.join(OUT, name + '.ini')
    open(bp, 'w').write("\n".join(lines_bp) + "\n")
    return bp

def action_newcity():
    """drive boot all the way into a NEW CITY: force the title screen's form_do to return
    object 1 (the New City hotspot), then force the shared dialog runner's form_do (the
    city-name/difficulty dialog - Easy + 'HERESVILLE' are preselected, the result value is
    ignored) so the flow proceeds into terrain generation and the edit window."""
    # -- gate 1: run_title_screen's form_do -> 1 (New City) --
    rts = fn_addr('BOOT.O', 'run_title_screen')
    # source call order: Setpallete, form_dial, form_dial, objc_draw, form_do, ...
    call1, resume1, form_do = nth_jsr(rts, 4)
    # sanity: jsr #1 and #2 are both form_dial - same target, or the layout changed
    _, _, t1 = nth_jsr(rts, 1)
    _, _, t2 = nth_jsr(rts, 2)
    if t1 != t2:
        sys.exit("gen_inject: run_title_screen call layout changed (jsr1 0x%x != jsr2 0x%x)" % (t1, t2))
    # -- gate 2: run_centered_dialog's form_do -> 8 (exit; the first dialog after the title
    #    is the new-city dialog, so :once lands there) --
    rcd = fn_addr('DIALOG.O', 'run_centered_dialog')
    # source call order: form_center, form_dial, form_dial, objc_draw, form_do, ...
    call2, resume2, fd2 = nth_jsr(rcd, 4)
    if fd2 != form_do:
        sys.exit("gen_inject: run_centered_dialog jsr#4 (0x%x) != form_do (0x%x) - layout changed"
                 % (fd2, form_do))
    # NOTE the trailing `c`: after running an action file Hatari stays in the debugger, halting
    # emulation.  Without it the run stops at the first injected call and nothing downstream
    # executes - which silently makes every later breakpoint look "not reached".
    acts = {'newcity1.act': "r d0=1\nr pc=$%x\nc\n" % resume1,
            'newcity2.act': "r d0=8\nr pc=$%x\nc\n" % resume2}
    # gate > VBL 0x28: past TOS boot (spurious pre-load hits on TPA addresses), before the title
    bp = ["b pc = $%x && ($466).l > $28 :once :quiet :file %s" % (call1, os.path.join(OUT, 'newcity1.act')),
          "b pc = $%x && ($466).l > $28 :once :quiet :file %s" % (call2, os.path.join(OUT, 'newcity2.act'))]
    sys.stderr.write("newcity: title form_do-call@0x%x->1  dialog form_do-call@0x%x->8 (form_do=0x%x)\n"
                     % (call1, call2, form_do))
    return emit('newcity', bp, acts)

ACTIONS = {'newcity': action_newcity}

if __name__ == '__main__':
    if len(sys.argv) != 2 or sys.argv[1] not in ACTIONS:
        sys.exit(__doc__)
    print(ACTIONS[sys.argv[1]]())
