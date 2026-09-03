#!/usr/bin/env python3
"""ghidra_apply_names.py [--check] - apply the pending renames to the Ghidra database.

Names get settled outside Ghidra: a routine is identified by matching the shipped bytes
against a library member, or by what the code plainly does, and the finding lands in
recon/ghidra_export.json first.  This pushes those corrections back into the database, which
is the system of record, so the next export_ghidra.py run does not undo them.

It REFUSES to run unless the program GhidraMCP has open is SimCity.  That guard is the point
of the script: verify_asm.py and gen_sound.py used to read whichever program the GUI happened
to have open, and when that silently became a different binary one of them died on a KeyError
and the other resolved every symbol to garbage.  Renaming is a write - doing it to the wrong
program would be worse than either.

--check reports what it would do and changes nothing.
"""
import json, re, sys, urllib.error, urllib.request

B = "http://127.0.0.1:8089"

# address -> (name we believe is right, why).  Anything already correct is skipped.
PENDING = {
    0x437ba: ("vr_recfl",
              "GEM Fast VDI binding: matches VDIFAST.A(vdioutp1.o) _vr_recf byte for byte "
              "(12/12, reloc-masked).  Was named vdi_op114 after the opcode it loads."),
    0x437c6: ("v_circle",
              "GEM Fast VDI binding: matches VDIFAST.A(vdioutp1.o) _v_circl byte for byte "
              "(50/50, reloc-masked).  Was named vdi_gdp3 after its GDP sub-opcode."),
}


def get(ep, timeout=30):
    return urllib.request.urlopen(B + "/" + ep, timeout=timeout).read().decode()


def post(ep, payload, timeout=30):
    r = urllib.request.Request(B + "/" + ep, data=json.dumps(payload).encode(),
                               headers={"Content-Type": "application/json"})
    return urllib.request.urlopen(r, timeout=timeout).read().decode()


def main():
    check = "--check" in sys.argv
    try:
        banner = get("check_connection", timeout=5)
    except Exception as e:
        sys.exit("GhidraMCP is not answering on %s (%s).  Start Ghidra with the plugin." % (B, e))

    m = re.search(r"program '([^']+)'", banner)
    program = m.group(1) if m else "?"
    if not program.upper().startswith("SIMCITY"):
        sys.exit("Ghidra has '%s' open, not SimCity - refusing to rename anything.\n"
                 "Open the SimCity project (File > Open Project) and SIMCITY.PRG, then re-run."
                 % program)

    current = {}
    for line in get("list_functions?limit=8000").splitlines():
        mm = re.match(r"(\w+) at ([0-9a-fA-F]+)", line.strip())
        if mm:
            current[int(mm.group(2), 16)] = mm.group(1)

    todo = [(a, nm, why) for a, (nm, why) in sorted(PENDING.items())
            if current.get(a) != nm]
    if not todo:
        print("nothing to do - all %d names already correct in '%s'" % (len(PENDING), program))
        return
    for a, nm, why in todo:
        was = current.get(a, "(no function)")
        if check:
            print("  would rename 0x%05x  %-14s -> %-14s  %s" % (a, was, nm, why))
            continue
        r = post("rename_function_by_address", {"function_address": "0x%x" % a,
                                                "new_name": nm})
        ok = "success" in r
        print("  0x%05x  %-14s -> %-14s  %s" % (a, was, nm, "ok" if ok else r[:60]))
        if ok:
            post("set_plate_comment", {"function_address": "0x%x" % a, "comment": why})
    if not check:
        print("\nRe-run recon/export_ghidra.py to refresh recon/ghidra_export.json.")


if __name__ == "__main__":
    main()
