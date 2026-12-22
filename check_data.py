"""Check an extracted Episode 1 directory without modifying it."""
# SPDX-License-Identifier: GPL-2.0-only
from pathlib import Path
from struct import iter_unpack, unpack_from
import argparse

REQUIRED = """
LEVEL0.000 PANEL.000 BLOCKS.000 SPRITES.000 MAINCHAR.000 PLANET.000
FONT2.0FN FONTBIG.0FN FONTINY.0FN FONTMN1.0FN FONTMN2.0FN SOUNDS.000
""".split()


def check(folder):
    if not folder.is_dir():
        raise ValueError(f"Not a directory: {folder}")
    files = {f.name.upper(): f for f in folder.iterdir() if f.is_file() and f.stat().st_size}
    missing = sorted(set(REQUIRED).difference(files))
    if missing:
        raise ValueError("Missing or empty: " + ", ".join(missing))
    if "SONG0.PSM" not in files:
        print("Warning: SONG0.PSM missing. Check the original music files.")
    bank = files["SOUNDS.000"].read_bytes()
    if len(bank) < 22:
        raise ValueError("SOUNDS.000 is truncated")
    table, = unpack_from("<I", bank, len(bank)-4)
    size = len(bank) - 4 - table
    if size <= 0 or size % 18:
        raise ValueError("Invalid SOUNDS.000 sample table")
    for _, offset, length in iter_unpack("<12sIH", bank[table:-4]):
        if offset + length > table:
            raise ValueError("Sample outside SOUNDS.000 data")
    print(f"Found Episode 1 startup files, {size // 18} samples and "
          f"{sum(name.endswith('.PSM') for name in files)} PSM tracks.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("folder", type=Path, help="path to roms/jazz on your card")
    try:
        check(parser.parse_args().folder)
    except (ValueError, OSError) as error:
        raise SystemExit(str(error))
