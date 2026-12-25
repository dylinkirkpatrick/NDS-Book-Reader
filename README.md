# NDS-Book-Reader

A book reader for the Nintendo DSi. It reads `.txt` files; PDFs are converted to text on your computer with `tools/pdf2txt.py`.

Current version: **1.0**

## Features
- Book list and page turning with the buttons
- Press B to save your place and exit

## Build
Install BlocksDS with the Wonderful Toolchain, then run:

    bash setup.sh

The ROM is created at `~/bookreader/bookreader.nds`.

## Add books
Put `.txt` files in a `books` folder at the top level of the SD card.
To convert a PDF:

    pip install pypdf
    python tools/pdf2txt.py mybook.pdf

Scanned PDFs need OCR first. Images and page layout are not kept.
