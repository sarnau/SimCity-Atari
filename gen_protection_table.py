#!/usr/bin/env python3
"""
gen_protection_table.py — regenerate SimCity's (Atari ST) copy-protection table.

SimCity uses a manual-lookup ("printed table") protection. At startup
`copy_protection_check` (@0x3b098) picks a random challenge 0..351, shows the
player a city name plus a page/row/column reference into the printed manual
table, and asks for that city's population (or, on a coin-flip, its name). The
expected answer is *computed*, not stored: `protection_answer` (@0x3b32a) runs a
keystream/feedback cipher over a seed table in the DATA segment.

This script reproduces that cipher straight from SIMCITY.PRG and prints the full
352-entry challenge/answer table — the same data that was printed in the manual.

The cipher (per round):
    b = ((prev2 + prev + 0x55) & 0xff) XOR seed[sp++]
emitting bytes until at least 5 have been produced AND a 0 byte appears (the
string terminator); `prev2`/`prev` are the two previous output bytes and carry
across rounds, and the seed pointer `sp` advances monotonically. Round N (0-based)
yields the answer for challenge N: bytes[0:4] little-endian = the population,
bytes[4:] (NUL-terminated) = the city name.

The manual coordinate shown for challenge c is:
    page = c // 88,  row = (c % 88) // 12,  col = (c % 88) % 12
(4 pages, a 12-column grid). page/row/col are NOT printed as numbers: the dialog
draws each as one of 12 graphic "square" icons (RSC images 0..11, loaded into
protection_ref_table by gem_init), and the printed manual's row/column headers use
the same 12 symbols. The player matches symbols, not digits. The 0..11 indices
below are therefore symbol indices (which icon), used here as an unambiguous key.
"""

import os
import sys
import struct
import csv

PRG_BASE, PRG_HDR = 0x30000, 0x1C
SEED_ADDR = 0x583ec        # protection_seed_table (DATA segment)
NUM_CHALLENGES = 352       # Rand(0x15f) -> 0..351
PAGE_SPAN, ROW_SPAN = 88, 12


def prg_offset(addr):
    return addr - PRG_BASE + PRG_HDR


def load_seed(prg, want_bytes=8192):
    off = prg_offset(SEED_ADDR)
    return prg[off:off + want_bytes]


def generate_table(seed):
    """Run the keystream once; yield one (population, name) per challenge."""
    prev2 = prev = 0
    sp = 0
    table = []
    for _ in range(NUM_CHALLENGES):
        buf = bytearray()
        count = 0
        while count < 5 or prev != 0:
            b = ((prev2 + prev + 0x55) & 0xFF) ^ seed[sp]
            buf.append(b)
            prev2, prev = prev, b
            sp += 1
            count += 1
        population = buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24)
        name = bytes(buf[4:]).split(b"\x00")[0].decode("latin-1")
        table.append((population, name))
    return table


def coordinate(challenge):
    page = challenge // PAGE_SPAN
    within = challenge % PAGE_SPAN
    return page, within // ROW_SPAN, within % ROW_SPAN


def main():
    here = os.path.dirname(__file__)
    prg_path = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "simcity", "SIMCITY.PRG")
    csv_path = sys.argv[2] if len(sys.argv) > 2 else None
    if not os.path.exists(prg_path):
        sys.exit("SIMCITY.PRG not found: %s" % prg_path)

    seed = load_seed(open(prg_path, "rb").read())
    table = generate_table(seed)

    print("  #   page row col  population    city")
    print("  " + "-" * 54)
    for c, (pop, name) in enumerate(table):
        pg, rw, cl = coordinate(c)
        print("  %3d   %d    %d   %2d  %11s   %s" % (c, pg, rw, cl, format(pop, ","), name))
    print("\n%d challenges. page/row/col are symbol indices (0..11): the dialog and\n"
          "the manual show each as a graphic square icon, not a printed number." % len(table))

    if csv_path:
        with open(csv_path, "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["challenge", "page", "row", "col", "population", "city"])
            for c, (pop, name) in enumerate(table):
                pg, rw, cl = coordinate(c)
                w.writerow([c, pg, rw, cl, pop, name])
        print("Wrote CSV -> %s" % csv_path)


if __name__ == "__main__":
    main()
