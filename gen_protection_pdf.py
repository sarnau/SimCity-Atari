#!/usr/bin/env python3
"""
gen_protection_pdf.py — reproduce SimCity's (Atari ST) copy-protection lookup
table as a PDF, the way it was printed in the game manual.

Each of the 352 challenges is one table entry showing:
  * two graphic "square" icons — the row symbol and the column symbol the game
    displays in the protection dialog (extracted from SIMCITY.RSC),
  * the city name,
  * the city population.

The answers themselves are computed by the same keystream cipher the game uses
(see gen_protection_table.py); the icons are the 12 free-images (BITBLK #4..15)
that `get_rsc_image` / `protection_ref_table` draw for page/row/column.

Needs: pip install reportlab pillow.
"""

import os
import sys
import struct
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from gen_protection_table import load_seed, generate_table, coordinate  # noqa: E402

try:
    from PIL import Image
    from reportlab.lib.pagesizes import letter
    from reportlab.lib.units import mm
    from reportlab.lib import colors
    from reportlab.platypus import (SimpleDocTemplate, Table, TableStyle,
                                     Paragraph, Spacer, Image as RLImage, PageBreak)
    from reportlab.lib.styles import getSampleStyleSheet, ParagraphStyle
except ImportError as e:
    sys.exit("This script needs reportlab and pillow:  pip install reportlab pillow\n(%s)" % e)

PAGE_SPAN = 88          # entries per manual page (4 pages x 88 = 352)
ROWS_PER_COL = 44       # 88 entries laid out as 2 columns of 44


# --- extract the 12 square icons from SIMCITY.RSC (free-image / BITBLK) -------
def extract_icons(rsc_path, tmpdir, scale=6):
    rsc = open(rsc_path, "rb").read()
    hdr = struct.unpack(">18H", rsc[:36])
    frimg, nimg = hdr[8], hdr[16]
    offs = struct.unpack(">%dI" % nimg, rsc[frimg:frimg + 4 * nimg])
    paths = []
    for i, o in enumerate(offs):
        pdata, wb, hl = struct.unpack(">IHH", rsc[o:o + 8])
        bits = rsc[pdata:pdata + wb * hl]
        img = Image.new("L", (wb * 8, hl), 255)
        px = img.load()
        for row in range(hl):
            for byte in range(wb):
                b = bits[row * wb + byte]
                for bit in range(8):
                    if (b >> (7 - bit)) & 1:
                        px[byte * 8 + bit, row] = 0        # foreground = black
        img = img.resize((img.width * scale, img.height * scale), Image.NEAREST)
        p = os.path.join(tmpdir, "icon_%02d.png" % i)
        img.save(p)
        paths.append(p)
    return paths


# --- build the PDF -----------------------------------------------------------
def build_pdf(table, icons, out_path):
    styles = getSampleStyleSheet()
    city = ParagraphStyle("city", parent=styles["Normal"], fontName="Helvetica",
                          fontSize=8, leading=9)
    pop = ParagraphStyle("pop", parent=styles["Normal"], fontName="Helvetica-Bold",
                         fontSize=8, leading=9, alignment=2)      # right
    head = ParagraphStyle("head", parent=styles["Normal"], fontName="Helvetica-Bold",
                          fontSize=13, leading=16, spaceAfter=4)
    sub = ParagraphStyle("sub", parent=styles["Normal"], fontName="Helvetica",
                         fontSize=8, leading=10, textColor=colors.grey, spaceAfter=6)

    ICON = 11                                    # icon draw size (pt)

    def icon(idx):
        return RLImage(icons[idx], width=ICON, height=ICON)

    doc = SimpleDocTemplate(out_path, pagesize=letter,
                            leftMargin=14 * mm, rightMargin=14 * mm,
                            topMargin=12 * mm, bottomMargin=12 * mm,
                            title="SimCity (Atari ST) — Copy-Protection Table")
    story = []
    npages = (len(table) + PAGE_SPAN - 1) // PAGE_SPAN
    for mp in range(npages):
        entries = []
        for c in range(mp * PAGE_SPAN, min((mp + 1) * PAGE_SPAN, len(table))):
            pg, rw, cl = coordinate(c)
            popn, name = table[c]
            entries.append((rw, cl, name, popn))

        story.append(Paragraph("SimCity — City Population Table &nbsp;·&nbsp; Page %d of %d"
                               % (mp + 1, npages), head))
        story.append(Paragraph("Match the two squares shown in the game (row symbol, column symbol) "
                               "to find the city, then type its population.", sub))

        # 88 entries -> two side-by-side blocks of 44 rows; 8 columns total
        left = entries[:ROWS_PER_COL]
        right = entries[ROWS_PER_COL:]
        data = []
        for i in range(ROWS_PER_COL):
            row = []
            for b, block in enumerate((left, right)):
                if b == 1:
                    row.append("")                       # gap column between blocks
                if i < len(block):
                    rw, cl, name, popn = block[i]
                    row += [icon(rw), icon(cl), Paragraph(name, city),
                            Paragraph(format(popn, ","), pop)]
                else:
                    row += ["", "", "", ""]
            data.append(row)

        cw = [ICON + 3, ICON + 3, 46 * mm, 20 * mm]
        gap = 9 * mm
        t = Table(data, colWidths=cw + [gap] + cw)
        t.setStyle(TableStyle([
            ("VALIGN", (0, 0), (-1, -1), "MIDDLE"),
            ("TOPPADDING", (0, 0), (-1, -1), 1.5),
            ("BOTTOMPADDING", (0, 0), (-1, -1), 1.5),
            ("LEFTPADDING", (0, 0), (-1, -1), 2),
            ("RIGHTPADDING", (0, 0), (-1, -1), 2),
            ("ROWBACKGROUNDS", (0, 0), (3, -1), [colors.white, colors.Color(.95, .95, .95)]),
            ("ROWBACKGROUNDS", (5, 0), (-1, -1), [colors.white, colors.Color(.95, .95, .95)]),
        ]))
        story.append(t)
        if mp != npages - 1:
            story.append(PageBreak())

    doc.build(story)


def main():
    prg = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "simcity", "SIMCITY.PRG")
    rsc = sys.argv[2] if len(sys.argv) > 2 else os.path.join(HERE, "simcity", "SIMCITY.RSC")
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(HERE, "maps", "protection_table.pdf")
    for p in (prg, rsc):
        if not os.path.exists(p):
            sys.exit("not found: %s" % p)

    table = generate_table(load_seed(open(prg, "rb").read()))
    os.makedirs(os.path.dirname(out), exist_ok=True)
    with tempfile.TemporaryDirectory() as tmp:
        icons = extract_icons(rsc, tmp)
        build_pdf(table, icons, out)
    print("Wrote %d-entry protection table -> %s" % (len(table), out))


if __name__ == "__main__":
    main()
