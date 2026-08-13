#!/usr/bin/env python3
"""Phase-1 export: dump the SIMCITY Ghidra DB (functions, globals, enums, structs)
to recon/ghidra_export.json via the GhidraMCP HTTP API."""
import urllib.request, re, json, time, os, sys
B = "http://127.0.0.1:8089"
def get(ep, t=10):
    try: return urllib.request.urlopen(B + "/" + ep, timeout=t).read().decode()
    except Exception: return ""

OUT = os.path.join(os.path.dirname(__file__), "ghidra_export.json")

# ---- functions ----
funcs = []
rows = [l.strip() for l in get("list_functions?limit=8000").splitlines()]
flist = [(m.group(1), int(m.group(2), 16)) for l in rows
         for m in [re.match(r"(\w+) at ([0-9a-fA-F]+)", l)] if m]
flist.sort(key=lambda x: x[1])
print("functions:", len(flist))
deadline = time.time() + 900
for i, (name, addr) in enumerate(flist):
    if time.time() > deadline:
        print("  (deadline hit at %d)" % i); break
    d = get("decompile_function?address=0x%x" % addr)
    plate, sig, body = "", "", d
    m = re.match(r"\s*(/\*.*?\*/)\s*", d, re.S)
    if m:
        plate = m.group(1); d2 = d[m.end():]
    else:
        d2 = d
    sm = re.search(r"\n?\s*([A-Za-z_].*?\b%s\s*\([^;{]*\))\s*\n*\{" % re.escape(name), d2, re.S)
    if sm:
        sig = re.sub(r"\s+", " ", sm.group(1)).strip()
    funcs.append({"name": name, "addr": "0x%05x" % addr, "sig": sig,
                  "plate": plate.strip(), "decompile": d.strip()})
    if i % 60 == 0: print("  %d/%d" % (i, len(flist)))

# ---- globals ----
globs = []
for l in get("list_globals?limit=20000").splitlines():
    m = re.search(r"(\S+) @ (000[0-9a-fA-F]{5}) \[.*?\] \(([^)]*)\)", l)
    if m: globs.append({"name": m.group(1), "addr": "0x" + m.group(2), "type": m.group(3)})
print("globals:", len(globs))

# ---- data types: enums + structs ----
enums, structs = [], []
for l in get("list_data_types?limit=9000").splitlines():
    m = re.match(r"(\w+)\s*\|\s*(\w+)\s*\|\s*(\d+)\s*bytes", l.strip())
    if not m: continue
    nm, kind, size = m.group(1), m.group(2), int(m.group(3))
    if kind == "builtin" and re.search(r"\[\d+\]", nm): continue   # array-of typedefs
    ev = get("get_enum_values?enum_name=" + nm)
    if ev.startswith("Enumeration"):
        mem = {}
        for el in ev.splitlines():
            em = re.match(r"(\w+)\s*\|\s*(\d+)", el.strip())
            if em: mem[em.group(1)] = int(em.group(2))
        if mem: enums.append({"name": nm, "size": size, "members": mem}); continue
    sl = get("get_struct_layout?struct_name=" + nm)
    if sl.startswith("Structure"):
        fields = []
        for sfl in sl.splitlines():
            fm = re.match(r"\s*(\d+)\s*\|\s*(\d+)\s*\|\s*(.+?)\s*\|\s*(\w+)\s*$", sfl)
            if fm: fields.append({"off": int(fm.group(1)), "size": int(fm.group(2)),
                                  "type": fm.group(3).strip(), "name": fm.group(4)})
        if fields: structs.append({"name": nm, "size": size, "fields": fields})
print("enums:", len(enums), " structs:", len(structs))

json.dump({"functions": funcs, "globals": globs, "enums": enums, "structs": structs},
          open(OUT, "w"), indent=1)
print("wrote", OUT, "  (%d funcs)" % len(funcs))
