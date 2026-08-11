#!/usr/bin/env python3
"""Convert the reconstruction to K&R C in place, because Sozobon hcc (the compiler
the original was built with) is a pre-ANSI K&R compiler: it rejects ANSI prototypes
with typed params and `(void)` param lists (probed under Hatari - see tools/hatari).
This is also the *faithful* form; the 1990 source was necessarily K&R.

Transforms (function bodies and expressions are left untouched - hcc accepts those):
  * prototypes            `RET name(TYPE a, TYPE b);`  -> `RET name();`
  * function definitions  `RET name(TYPE a, TYPE b)\n{` ->
                          `RET name(a, b)\nTYPE a;\nTYPE b;\n{`
  * `(void)` param lists (proto/def/fn-ptr) -> `()`   (value-discarding casts kept)

Usage: python3 recon/kr_convert.py <file.c|file.h> ...   (edits in place)
Pure-data files (data*.c) have no functions/prototypes and should not be passed.
"""
import re, sys

# a value-discarding cast `(void)expr` is followed by an operand; a param list is
# followed by ;{,)= .  Same rule as gen_atari_build.py.
VOID_PARAM = re.compile(r'([A-Za-z0-9_)])(\s*)\(void\)(?=\s*[;{,)=])')

# start of a top-level declarator: column 0, return type (may contain ` * `), name, '('
FUNC_START = re.compile(r'^([A-Za-z_][\w \t\*]*?)([A-Za-z_]\w*)[ \t]*\(', re.M)

def match_paren(s, i):
    """s[i] == '(' ; return index just past the matching ')'."""
    depth = 0
    while i < len(s):
        c = s[i]
        if c == '(': depth += 1
        elif c == ')':
            depth -= 1
            if depth == 0: return i + 1
        i += 1
    return -1

def split_params(p):
    """split a param list on top-level commas (respect nested parens)."""
    out, depth, cur = [], 0, ""
    for c in p:
        if c == '(' : depth += 1
        if c == ')' : depth -= 1
        if c == ',' and depth == 0:
            out.append(cur); cur = ""
        else:
            cur += c
    if cur.strip(): out.append(cur)
    return [x.strip() for x in out]

def param_name(p):
    """bare declarator name = last identifier token in the param decl."""
    ids = re.findall(r'[A-Za-z_]\w*', p)
    return ids[-1] if ids else None

def convert(text):
    text = VOID_PARAM.sub(r'\1\2()', text)
    # a prototype after a multi-line comment can share the `*/` line (`… */ RET f(…);`);
    # break it onto its own line so the column-0 declarator scan sees it.
    text = re.sub(r'\*/[ \t]+(?=[A-Za-z_])', '*/\n', text)
    out, pos = [], 0
    for m in FUNC_START.finditer(text):
        if m.start() < pos:                      # inside an already-handled span
            continue
        lparen = m.end() - 1
        rparen = match_paren(text, lparen)
        if rparen < 0:
            continue
        params = text[lparen + 1:rparen - 1].strip()
        # what follows the ')' decides: '{' = definition, ';' = prototype, else skip
        j = rparen
        while j < len(text) and text[j] in ' \t\r\n':
            j += 1
        kind = text[j] if j < len(text) else ''
        if kind not in '{;':
            continue
        ret, name = m.group(1), m.group(2)
        if params in ('', 'void'):
            head = "%s%s()" % (ret, name)
        elif kind == ';':                        # prototype -> empty
            head = "%s%s()" % (ret, name)
        else:                                    # definition -> K&R
            ps = split_params(params)
            names = ", ".join(param_name(p) for p in ps)
            decls = "".join("\n%s;" % p for p in ps)
            head = "%s%s(%s)%s" % (ret, name, names, decls)
        out.append(text[pos:m.start()])
        out.append(head)
        pos = rparen
    out.append(text[pos:])
    return "".join(out)

if __name__ == "__main__":
    for path in sys.argv[1:]:
        src = open(path).read()
        dst = convert(src)
        if dst != src:
            open(path, "w").write(dst)
            print("K&R: %s" % path)
        else:
            print("--   %s (no change)" % path)
