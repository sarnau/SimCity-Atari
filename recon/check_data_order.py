#!/usr/bin/env python3
"""check_data_order.py <objdir> [--fix] - is each module's data in the order
the original lays it out?

hcc emits a module's data in the order the definitions appear in the file, so
the source order has to match the address order.  Where a module keeps its
tables as statics inside a function they can be reordered freely within that
function; file-scope definitions can move anywhere in the file.
"""
import importlib.util, os, re, sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
spec = importlib.util.spec_from_file_location("dl", os.path.join(REPO, "recon", "data_layout.py"))
dl = importlib.util.module_from_spec(spec)
_argv = sys.argv
sys.argv = ["data_layout.py", _argv[1]]
spec.loader.exec_module(dl)
FIX = "--fix" in _argv

ADDR = {n: a for a, n in dl.SYMS}
WORDS = {}
for _n, _a in ADDR.items():
    WORDS.setdefault(tuple(sorted(_n.lower().split("_"))), []).append(_n)


def addr_of(n):
    if n in ADDR:
        return ADDR[n]
    c = WORDS.get(tuple(sorted(n.lower().split("_"))), [])
    return ADDR[c[0]] if len(c) == 1 else None


DEF = re.compile(r'(\s*)(static\s+)?(.+?)\s*=\s*[{&(\-0-9"\']')
FN = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \t]*?\**\s*([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*$')


def blocks_of(path):
    """(name, addr, first, last, scope) for each initialised definition"""
    lines = open(path).read().split("\n")
    out, i, fn = [], 0, None
    while i < len(lines):
        if FN.match(lines[i].rstrip()):
            fn = lines[i]
        m = DEF.match(lines[i])
        bad = ("==" in lines[i] or "!=" in lines[i] or ">=" in lines[i]
               or "<=" in lines[i] or lines[i].lstrip().startswith(
                   ("/*", "*", "//", "return", "if", "else", "while", "for",
                    "switch", "}", "case")))
        if not m or bad:
            i += 1
            continue
        decl = re.sub(r'\[[^\]]*\]', '', m.group(3))
        ids = re.findall(r'[A-Za-z_][A-Za-z0-9_]*', decl)
        if not ids or len(ids) < 2:
            i += 1
            continue
        name = ids[-1]
        a = addr_of(name)
        if a is None:
            i += 1
            continue
        s = i
        depth = lines[i].count("{") - lines[i].count("}")
        while depth > 0 or not lines[i].rstrip().endswith(";"):
            i += 1
            if i >= len(lines):
                break
            depth += lines[i].count("{") - lines[i].count("}")
        out.append((name, a, s, i, fn if m.group(2) else None))
        i += 1
    return lines, out


print("%-22s %5s  %s" % ("module", "defs", "order"))
for sp in sorted(__import__("glob").glob(os.path.join(REPO, "src", "*.c"))):
    lines, bl = blocks_of(sp)
    if len(bl) < 2:
        continue
    addrs = [a for _, a, _, _, _ in bl]
    inv = sum(1 for x, y in zip(addrs, addrs[1:]) if y < x)
    if inv == 0:
        print("%-22s %5d  ok" % (os.path.basename(sp), len(bl)))
        continue
    print("%-22s %5d  %d inversions" % (os.path.basename(sp), len(bl), inv))
    if not FIX:
        continue
    # reorder each contiguous group that shares a scope
    # A block's statics all sit before its first statement, so they are
    # contiguous apart from blank lines and comments; treat those as part of
    # the run or the toolbar tables never group together.
    def only_filler(a, b):
        return all(not lines[k].strip() or lines[k].lstrip().startswith(("/*", "*", "//"))
                   for k in range(a, b))

    groups, cur = [], [bl[0]]
    for b in bl[1:]:
        if b[4] == cur[-1][4] and only_filler(cur[-1][3] + 1, b[2]):
            cur.append(b)
        else:
            groups.append(cur); cur = [b]
    groups.append(cur)
    out, moved = list(lines), 0
    for g in reversed(groups):
        if len(g) < 2:
            continue
        order = [x[0] for x in g]
        srt = sorted(g, key=lambda x: x[1])
        if [x[0] for x in srt] == order:
            continue
        body = []
        for _, _, s, e, _ in srt:
            body.extend(lines[s:e + 1])
            body.append("")
        if body and body[-1] == "":
            body.pop()
        out[g[0][2]:g[-1][3] + 1] = body
        moved += sum(1 for a, b2 in zip(order, [x[0] for x in srt]) if a != b2)
    if moved:
        open(sp, "w").write("\n".join(out))
        print("    reordered, %d definitions changed position" % moved)
