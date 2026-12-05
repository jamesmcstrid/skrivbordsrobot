#!/usr/bin/env python3
"""Gör om skärmbilderna från bild-prov (PPM) till PNG, och sätter ihop dem
till en översikt. Bara standardbiblioteket, ingen Pillow.

Användning: python3 ppm-till-png.py <mapp>
"""

import struct
import sys
import zlib
from pathlib import Path


def las_ppm(fil):
    data = fil.read_bytes()
    delar = data.split(b"\n", 3)
    if delar[0] != b"P6" or delar[2] != b"255":
        raise ValueError(f"{fil}: inte en PPM-fil av rätt sort")
    bredd, hojd = (int(v) for v in delar[1].split())
    punkter = delar[3]
    if len(punkter) != bredd * hojd * 3:
        raise ValueError(f"{fil}: fel längd")
    return bredd, hojd, punkter


def skriv_png(fil, bredd, hojd, punkter):
    def bit(namn, innehall):
        return struct.pack(">I", len(innehall)) + namn + innehall + struct.pack(">I", zlib.crc32(namn + innehall))

    rader = b"".join(b"\x00" + punkter[y * bredd * 3:(y + 1) * bredd * 3] for y in range(hojd))
    fil.write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + bit(b"IHDR", struct.pack(">IIBBBBB", bredd, hojd, 8, 2, 0, 0, 0))
        + bit(b"IDAT", zlib.compress(rader, 9))
        + bit(b"IEND", b"")
    )


def halvera(bredd, hojd, punkter):
    """Halv storlek: medelvärdet av fyra bildpunkter."""
    ut = bytearray()
    for y in range(0, hojd - 1, 2):
        for x in range(0, bredd - 1, 2):
            for k in range(3):
                i = (y * bredd + x) * 3 + k
                ut.append((punkter[i] + punkter[i + 3] + punkter[i + bredd * 3] + punkter[i + bredd * 3 + 3] + 2) // 4)
    return bredd // 2, hojd // 2, bytes(ut)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    mapp = Path(sys.argv[1])
    filer = sorted(mapp.glob("skarm-*.ppm"))
    if not filer:
        sys.exit(f"Inga skarm-*.ppm i {mapp}. Kör make bilder.")

    sma = []
    for fil in filer:
        bredd, hojd, punkter = las_ppm(fil)
        skriv_png(fil.with_suffix(".png"), bredd, hojd, punkter)
        sma.append(halvera(bredd, hojd, punkter))

    # Översikten: fyra bilder i bredd, i halv storlek, med mörkgrått emellan.
    per_rad = 4
    b, h, _ = sma[0]
    mellan = 8
    rader = (len(sma) + per_rad - 1) // per_rad
    bredd = per_rad * b + (per_rad + 1) * mellan
    hojd = rader * h + (rader + 1) * mellan
    duk = bytearray(bytes([70, 70, 70]) * (bredd * hojd))
    for nr, (_, _, punkter) in enumerate(sma):
        x0 = mellan + (nr % per_rad) * (b + mellan)
        y0 = mellan + (nr // per_rad) * (h + mellan)
        for y in range(h):
            start = ((y0 + y) * bredd + x0) * 3
            duk[start:start + b * 3] = punkter[y * b * 3:(y + 1) * b * 3]
    skriv_png(mapp / "oversikt.png", bredd, hojd, bytes(duk))
    print(f"{len(filer)} bilder och oversikt.png skrivna i {mapp}.")


if __name__ == "__main__":
    main()
