#!/usr/bin/env python3
"""ghidra_apply_types.py [--check] - push the reconstruction's types, labels and findings
back into the Ghidra database.

The database is the system of record for names; this only sends back what was learned
OUTSIDE it - a size settled by working out the worst case a routine can reach, a symbol the
hand-asm names that Ghidra never saw a reference to, a conclusion about a region nothing
references.  It deliberately does NOT push our names over Ghidra's: many of the tree's
identifiers are hand de-collisions for Sozobon's 8-character symbols
(residential_btn_pixels_tool for tool_residential_btn_pixels), and those are worse names, not
better ones.  Renames go the other way, one at a time, through ghidra_apply_names.py.

Like that script it refuses to run unless GhidraMCP has SimCity open.

    python3 recon/ghidra_apply_types.py --check     # report, change nothing
    python3 recon/ghidra_apply_types.py
"""
import json, os, re, sys, urllib.error, urllib.request

B = "http://127.0.0.1:8089"
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))

# ---- sizes settled outside Ghidra.  address -> (name, ghidra type, why)
RETYPE = {
    0x87138: ("g_minimap_bitmap", "MINIMAP_ROW[108]",
              "108 rows, not the 100 the image is.  The MFDB at 0x5ee06 declares 128x100x4 = "
              "6400 bytes, but draw_sprite_map_markers plots an 8-row icon at y = "
              "g_sprite_y >> 4, which reaches 100 at the map's bottom edge, and "
              "plot_map_icon8_draw's last movep.l writes 0x1c6 past its start: y=100, x=15 "
              "gives 100*64 + 57 + 0x1c6 = 6911, the last byte of 6912.  g_graph_bitmap "
              "starts at 0x88c38, exactly there."),
    0x582ce: ("default_city_name", "char[12]",
              "12 bytes, not 11: the object runs to cityfile_header at 0x582da.  "
              '"HERESVILLE" is 10 characters and a NUL, so the last byte is padding.'),
}

# ---- data corrections with a recorded proof, applied IN ORDER (the renames swap names, so
#      the sequence matters).  (address, new name, type or None, why)
RENAME_DATA = [
    (0x5d134, "g_ticker_pos", "short",
     "The ticker's scroll position, not g_msg_table[0].priority: ten absolute word accesses, "
     "`move.w #1` from clear_messages and bring_win_to_top, stepped by send_messages.  Every "
     "table access in the original goes through the base at 0x5d136 with priority at +4, so "
     "g_msg_table[0].priority is 0x5d13a - six bytes away."),
    (0x5d136, "g_msg_table", "MSG_INFO[50]",
     "The message table proper.  Was a second label of the same name one short earlier."),
    (0x5fd7e, "plane_dx_tab_tail", None,
     "Interior of plane_dx_tab: update_airplane indexes the WHOLE twelve-entry table from "
     "0x5fd78, so the [3]+[9] split was Ghidra seeing no reference to the tail's address."),
    (0x5fd90, "plane_dy_tab", "short[12]",
     "The two tables were named backwards: this is the one added to g_y_sprite."),
    (0x75988, "g_pollution_max_loc", "short",
     "g_max_pol_x and g_max_pol_y are two separate shorts, not one long: "
     "pollution_landvalue_scan writes `g_max_pol_x = x * 2` and `g_max_pol_y = y * 2`, and "
     "do_monster_sprite reads each on its own (<< 4) to head for the pollution peak.  The "
     "4-byte item here overlapped g_max_pol_y at 0x7598a."),
    (0x7598a, "g_max_pol_y", "short", "The y half; see 0x75988."),
    (0x5fd78, "plane_dx_tab", "short[12]",
     "Twelve entries - frame runs 0..11, 1..8 being the eight compass directions and 9..11 "
     "the climb-out.  The pairs decode as exact direction vectors, which is the proof: "
     "(0,-8) (6,-6) (8,0) (6,6) (0,8) (-6,6) (-8,0) (-6,-6).  Added to g_x_sprite, so dx."),
]

# ---- symbols the hand-asm names that Ghidra has no reference to, so never created.
#      Read from include/simcity.h, which carries each one's address.
def header_symbols():
    out = {}
    for l in open(os.path.join(ROOT, "include", "simcity.h")):
        m = re.match(r'^extern\s+(.+?)\s+(\**)(\w+)\s*((?:\[[^\]]*\])*)\s*;\s*/\* (0x[0-9A-Fa-f]+)', l)
        if m:
            ty = (m.group(1) + " " + m.group(2)).strip()
            out[int(m.group(5), 16)] = (m.group(3), ty, m.group(4))
    return out

# ---- what this session established about regions, as comments on the address
NOTES = {
    0x824d8: "g_map_offscreen and map_view_pixels are ONE buffer, not two: the map view's "
             "four-plane offscreen bitmap, 256x152 = 19456 bytes = 19 tile rows of 8 scanlines "
             "at 128 bytes.  render.s draws tiles and sprites into it and toolart.c's GEM "
             "USERDEF blits it to the screen.  The MFDB there says the height is 160, but "
             "nothing reads that field - measured under Hatari 2026-09-06, scanlines 0..151 "
             "reach the screen verbatim and 152 never does.",
    0x7310e: "808 bytes (to gl_work_out at 0x73436) that NOTHING references: no relocated "
             "longword in TEXT or DATA targets any address in this range, and the 68000 "
             "cannot reach it another way - absolute-short cannot encode 0x7310e and "
             "PC-relative is ~190KB out of range.  Most likely a file-scope common: Sozobon "
             "LD allocates a common whether or not anything references it.  Not an archive "
             "member's - the largest BSS/common in DLIBS.A, LIBM.A, AESFAST.A and VDIFAST.A "
             "is wildcard.o's 320.  NOT a page-aligned screen buffer: g_screen_base is "
             "xbios(Physbase), and the binary has no Setscreen/Logbase/Vsync call at all.",
    0x82414: "20 bytes between sim_map's end and task_tcb_array that nothing references.  "
             "sim_map is exactly 24000 - the city-file section table at 0x5838a ends "
             "{sim_map, 0x5dc0}, and 128 + 6*480 + 240 + 24000 = 27248, the size of a .CTY.  "
             "Most likely the scheduler's wait queue: task_create's enqueue path works on a "
             "count at +2 and 4-byte slots at +4, which is 20 bytes for four slots, and that "
             "path is dead (every caller passes TASK_SCHEDULED, so the a4 holding the queue "
             "is never loaded) - which is why nothing takes its address.",
    0x75be4: "cityfile_buf, city_file_buffer, g_map_tem, g_map_tem2 and g_terrain_mem2 are "
             "ONE 27248-byte buffer - exactly one .CTY file.  cityfile.c reads and writes the "
             "whole record through it, and init_map_pointers carves the two smooth-scratch "
             "maps and the second terrain map out of the SAME bytes at +1000, +5000 and "
             "+9000 (= 0x75fcc, 0x76f6c, 0x77f0c).",
    0x72fcc: "aes_pblock, aes_contrl and aes_global are ONE 64-byte object: appl_init "
             "(0x43122) clears 32 words from here, then stores a0+0x18 into pblock[0] and "
             "a0+0x22 into pblock[1].  aes_call and aes_call2 marshal into it with "
             "movep.l %d0,(0x19,%a0), up to +0x1f - eight bytes past pblock alone.",
}


def get(ep, timeout=60):
    return urllib.request.urlopen(B + "/" + ep, timeout=timeout).read().decode()


def post(ep, payload, timeout=60):
    r = urllib.request.Request(B + "/" + ep, data=json.dumps(payload).encode(),
                               headers={"Content-Type": "application/json"})
    try:
        return urllib.request.urlopen(r, timeout=timeout).read().decode()
    except urllib.error.HTTPError as e:
        return "HTTP %s %s" % (e.code, e.read().decode()[:80])


def main():
    check = "--check" in sys.argv
    try:
        banner = get("check_connection", timeout=5)
    except Exception as e:
        sys.exit("GhidraMCP is not answering on %s (%s)." % (B, e))
    m = re.search(r"program '([^']+)'", banner)
    program = m.group(1) if m else "?"
    if not program.upper().startswith("SIMCITY"):
        sys.exit("Ghidra has '%s' open, not SimCity - refusing to write anything." % program)

    have = {}
    for l in get("list_globals?limit=8000").splitlines():
        mm = re.match(r'(\S+) @ ([0-9a-fA-F]+) \[(\w+)\] \(([^)]*)\)', l.strip())
        if mm:
            have.setdefault(int(mm.group(2), 16), []).append((mm.group(1), mm.group(4)))

    print("== retype (%d) ==" % len(RETYPE))
    for a, (nm, ty, why) in sorted(RETYPE.items()):
        cur = ", ".join("%s (%s)" % g for g in have.get(a, [])) or "(nothing)"
        print("  0x%05x %-22s %-20s <- %s" % (a, nm, ty, cur))
        if not check:
            print("        %s ; %s" % (post("apply_data_type", {"address": "0x%x" % a,
                                                               "type_name": ty}).strip()[:40],
                                       post("set_disassembly_comment",
                                            {"address": "0x%x" % a, "comment": why}).strip()[:30]))

    # list_globals only enumerates symbols that carry a data type, so an address missing from
    # it may still have a plain label.  Ask the database instead of guessing: create_label
    # answers "already exists at 0x..." and that answer, with the same address, IS the check.
    print("\n== data corrections (%d) ==" % len(RENAME_DATA))
    for a, nm, ty, why in RENAME_DATA:
        cur = ", ".join("%s (%s)" % g for g in have.get(a, [])) or "(no symbol)"
        print("  0x%05x %-20s %-14s <- %s" % (a, nm, ty or "", cur))
        if check:
            continue
        r = post("rename_data", {"address": "0x%x" % a, "newName": nm})
        ok = "success" in r.lower() or "renamed" in r.lower()
        if not ok:
            # NEVER apply the type when the rename did not take.  These pairs are a rename AND
            # a resize of the same object; applying one without the other leaves the database
            # saying something neither side believes - a label reading g_msg_table on a short,
            # and a twelve-entry plane_dx_tab still called sprite_anim_tab_5fd78 while the
            # array it absorbed shrinks to a bare short.  (Learned by doing it.)
            print("        REFUSED, type NOT applied: %s" % r.strip()[:100])
            continue
        if ty:
            post("apply_data_type", {"address": "0x%x" % a, "type_name": ty})
        post("set_disassembly_comment", {"address": "0x%x" % a, "comment": why})

    hdr = header_symbols()
    cand = sorted(a for a in hdr if a not in have)
    print("\n== labels the type listing does not show (%d) ==" % len(cand))
    made = present = wrong = 0
    for a in cand:
        nm, ty, dims = hdr[a]
        r = post("create_label", {"address": "0x%x" % a, "name": nm}) if not check else ""
        if check:
            print("  0x%05x %-28s %s%s" % (a, nm, ty, dims))
            continue
        if "success" in r.lower() or "created" in r.lower():
            made += 1
            if ty and not ty.endswith("*"):
                post("apply_data_type", {"address": "0x%x" % a,
                                         "type_name": ty + dims if dims else ty})
        elif re.search(r"already exists at (?:address )?0x0*%x\b" % a, r):
            present += 1
        else:
            wrong += 1
            print("  0x%05x %-28s %s" % (a, nm, r.strip()[:70]))
    if not check:
        print("  %d created, %d already there at the same address, %d disagree"
              % (made, present, wrong))

    print("\n== findings recorded as comments (%d) ==" % len(NOTES))
    for a, txt in sorted(NOTES.items()):
        print("  0x%05x %s..." % (a, txt[:72]))
        if not check:
            post("set_disassembly_comment", {"address": "0x%x" % a, "comment": txt})
    if check:
        print("\n--check: nothing was written.")


if __name__ == "__main__":
    main()
