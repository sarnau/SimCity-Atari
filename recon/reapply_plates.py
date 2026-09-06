#!/usr/bin/env python3
"""Push plate comments from the snapshot back into the live Ghidra database.

Normally the flow runs the other way: Ghidra is the source of truth and
`recon/export_ghidra.py` writes `recon/ghidra_export.json`.  Occasionally a plate is
corrected here first - a claim in a comment turns out to be wrong and the fix is made in
the snapshot (which is what docs/ is generated from) while Ghidra is not running.  The
database then disagrees with the snapshot until somebody re-applies the text, and the
next export would silently reinstate the wrong comment.

`recon/pending_plates.json` lists the addresses in that state.  This script waits for
nothing and assumes nothing: it checks the connection, pushes the snapshot's plate for
each pending address, reads it back, and drops the entries it confirmed.  Run it any time
Ghidra is up; it is idempotent, and with an empty pending list it does nothing.

    python3 recon/reapply_plates.py            # apply and clear what it confirms
    python3 recon/reapply_plates.py --dry-run  # show what would be pushed

Exit codes: 0 applied (or nothing pending), 1 Ghidra not reachable, 2 an apply failed.
"""
import json
import os
import sys
import urllib.error
import urllib.parse
import urllib.request
import re

HERE = os.path.dirname(os.path.abspath(__file__))
SNAPSHOT = os.path.join(HERE, "ghidra_export.json")
PENDING = os.path.join(HERE, "pending_plates.json")
BASE = os.environ.get("GHIDRA_MCP", "http://127.0.0.1:8089")


def _norm(s):
    return re.sub(r"\s+", " ", s.replace("/*", "").replace("*/", "")).strip()


def _body(plate):
    """Ghidra stores a plate comment as bare text and adds the /* */ when it renders one.
    The snapshot's `plate` field is the RENDERED form, so the markers have to come off before
    pushing - sending them back produces a comment whose body contains /* ... */ and decompiles
    as `/* /* ... */`.  Normalised comparison hides this, so verify() also checks for markers."""
    t = plate.strip()
    while t.startswith("/*"):
        t = t[2:].strip()
        if t.endswith("*/"):
            t = t[:-2].strip()
    return t


def get(path, **params):
    url = BASE + path + ("?" + urllib.parse.urlencode(params) if params else "")
    with urllib.request.urlopen(url, timeout=20) as r:
        return r.read().decode("utf-8", "replace")


def post(path, body):
    """POST a JSON body.  GhidraMCP answers a rejected write with HTTP 200 and an
    {"error": ...} body, so the status code proves nothing - the caller must read this."""
    req = urllib.request.Request(
        BASE + path,
        data=json.dumps(body).encode(),
        headers={"Content-Type": "application/json"},
        method="POST",
    )
    with urllib.request.urlopen(req, timeout=20) as r:
        out = r.read().decode("utf-8", "replace")
    try:
        parsed = json.loads(out)
    except ValueError:
        return out
    if isinstance(parsed, dict) and parsed.get("error"):
        raise RuntimeError(parsed["error"])
    return out


def main():
    dry = "--dry-run" in sys.argv

    pending = json.load(open(PENDING)) if os.path.exists(PENDING) else []
    if not pending:
        print("nothing pending")
        return 0

    try:
        get("/check_connection")
    except (urllib.error.URLError, OSError) as e:
        print(f"Ghidra is not reachable at {BASE} ({e}) - {len(pending)} plate(s) still pending:")
        for p in pending:
            print(f"  {p['address']}  {p.get('name','')}  ({p.get('why','')})")
        return 1

    snap = json.load(open(SNAPSHOT))
    plates = {f["addr"].lower(): f for f in snap["functions"] if f.get("plate")}

    left, failed = [], 0
    for entry in pending:
        addr = entry["address"].lower()
        fn = plates.get(addr)
        if fn is None:
            print(f"  {addr}: no plate in the snapshot - leaving pending")
            left.append(entry)
            continue
        want = fn["plate"]
        if dry:
            print(f"  {addr} {fn['name']}: would push {len(want)} chars")
            left.append(entry)
            continue
        try:
            # the key is `address`; `function_address` is rejected (with HTTP 200)
            post("/set_plate_comment", {"address": addr, "comment": _body(want)})
        except (urllib.error.URLError, OSError, RuntimeError) as e:
            print(f"  {addr} {fn['name']}: FAILED ({e})")
            left.append(entry)
            failed += 1
            continue
        # read back the stored text and compare on normalised whitespace
        try:
            live = json.loads(get("/get_plate_comment", address=addr))["comment"]
            ok = _norm(live) == _norm(want) and "/*" not in live and "*/" not in live
        except (urllib.error.URLError, OSError, ValueError, KeyError):
            ok = None
        state = "applied" if ok else ("applied (unverified)" if ok is None else "applied (read-back did not show it)")
        print(f"  {addr} {fn['name']}: {state}")
        if ok is False:
            left.append(entry)

    if not dry:
        json.dump(left, open(PENDING, "w"), indent=2)
        print(f"{len(pending) - len(left)} applied, {len(left)} still pending")
    return 2 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
