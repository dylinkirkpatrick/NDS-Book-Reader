#!/usr/bin/env python3
"""Convert PDFs to .txt books for the DSi reader.

Setup:  pip install pypdf
Use:    python pdf2txt.py book.pdf [more.pdf ...]
"""
import re
import sys
import unicodedata
from pathlib import Path

from pypdf import PdfReader

PUNCT = str.maketrans({"\u2018": "'", "\u2019": "'", "\u201c": '"', "\u201d": '"',
                       "\u2013": "-", "\u2014": "-", "\u00ad": ""})


def clean(text):
    # NFKD splits ligatures and accents; the DSi console only shows ASCII
    text = unicodedata.normalize("NFKD", text.translate(PUNCT))
    return "".join(c for c in text if not unicodedata.combining(c))


def paragraphs(lines):
    lengths = sorted(len(l) for l in lines if l)
    full = lengths[int(len(lengths) * 0.75)] if lengths else 0
    out, cur = [], ""
    for line in lines:
        if not line:
            continue
        if cur.endswith("-") and line[0].islower():
            cur = cur[:-1] + line          # rejoin a hyphenated word
        else:
            cur = f"{cur} {line}".strip()
        # a short line ending a sentence closes the paragraph
        if len(line) < full * 0.75 and line[-1] in ".!?\"':":
            out.append(cur)
            cur = ""
    if cur:
        out.append(cur)
    return out


def convert(path):
    lines = []
    for page in PdfReader(path).pages:
        found = [l.strip() for l in clean(page.extract_text() or "").splitlines()]
        lines += [l for l in found if not l.isdigit()]    # drop page numbers
    if not any(lines):
        print(f"{path.name}: no text found (probably a scan, needs OCR first)")
        return
    out = path.with_suffix(".txt")
    out.write_text("\n\n".join(paragraphs(lines)) + "\n", encoding="utf-8")
    print(f"{path.name} -> {out.name}")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for arg in sys.argv[1:]:
        try:
            convert(Path(arg))
        except Exception as e:
            print(f"{arg}: failed ({e})")
