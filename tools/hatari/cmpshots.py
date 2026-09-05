#!/usr/bin/env python3
"""Compare two emulator screenshots, and say what actually differs.

   tools/hatari/cmpshots.py a.png b.png [--crop out.png]

Prints the number of differing pixels and their bounding box, and with --crop writes the
two frames cropped to that box, stacked and magnified, which is usually enough to see what
moved.

Why this exists rather than `cmp`: SimCity does not reproduce its own frames, so a raw
comparison of two runs is meaningless without knowing WHERE they differ.  Three things move
on their own, and every one of them has been mistaken for a real difference at least once:

  * the terrain.  terraform.c reseeds from the VBL clock (g_mapgen_rng[0] = g_vbl_ticks),
    so a generated city is different every run, of every build.  Load a .CTY instead.
  * the sprites.  A train or helicopter one tile along is two runs sampled a sim tick apart.
  * the view box in the Maps window.  It is drawn in XOR and blinks; sample it twice and it
    is drawn once.  Both endpoints are identical between builds - it is the phase that differs.

So: compare against a LOADED city, park the mouse, and when a difference shows up, check
whether the other build produces the same frame a few ticks later before believing it.
"""
import sys
from PIL import Image

def main():
    a_path, b_path = sys.argv[1], sys.argv[2]
    crop = None
    if "--crop" in sys.argv:
        crop = sys.argv[sys.argv.index("--crop") + 1]
    a = Image.open(a_path).convert("RGB"); b = Image.open(b_path).convert("RGB")
    if a.size != b.size:
        sys.exit("different sizes: %s vs %s" % (a.size, b.size))
    pa, pb = a.load(), b.load()
    d = [(x, y) for y in range(a.height) for x in range(a.width) if pa[x, y] != pb[x, y]]
    total = a.width * a.height
    if not d:
        print("identical: 0 of %d pixels differ" % total)
        return 0
    xs = [p[0] for p in d]; ys = [p[1] for p in d]
    box = (min(xs), min(ys), max(xs) + 1, max(ys) + 1)
    print("%d of %d pixels differ (%.3f%%)  bbox x %d..%d y %d..%d"
          % (len(d), total, 100.0 * len(d) / total, box[0], box[2] - 1, box[1], box[3] - 1))
    if crop:
        pad = (max(0, box[0] - 6), max(0, box[1] - 6),
               min(a.width, box[2] + 6), min(a.height, box[3] + 6))
        ca, cb = a.crop(pad), b.crop(pad)
        w, h = ca.size
        out = Image.new("RGB", (w, h * 2 + 6), (255, 0, 255))   # magenta seam between them
        out.paste(ca, (0, 0)); out.paste(cb, (0, h + 6))
        k = max(1, min(8, 400 // max(w, h, 1)))
        out.resize((out.width * k, out.height * k), Image.NEAREST).save(crop)
        print("wrote %s - %s on top, %s below, %dx" % (crop, a_path, b_path, k))
    return 1

if __name__ == "__main__":
    sys.exit(main())
