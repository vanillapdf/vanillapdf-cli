#!/usr/bin/env python3
"""Write the signed PDF files used by the sign verify tests.

Usage: make_sign_fixtures.py <vanillapdf-cli executable> [<output directory>]

The output directory defaults to tests/fixtures/sign. The files are committed,
so this only has to be run to change or add one. Signing records the current
time, so every run writes different files.

Needs pikepdf (pip install pikepdf). It writes the whole file again, which breaks
the signature. Files where only some bytes may differ are therefore changed directly.
"""

import subprocess
import sys
from pathlib import Path

import pikepdf

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"

# Far more than any of the files has
HUGE_LENGTH = 9000000000000


def sign(executable, output):
    """Sign the minimal document with the test key."""
    subprocess.run(
        [executable, "sign", "add", FIXTURES / "minimal.pdf", "-o", output, "-k", FIXTURES / "test.p12"],
        check=True)


def add_after_signing(signed, output):
    """Add to the end of the file, which the signature does not cover."""
    output.write_bytes(signed.read_bytes() + b"\n% added later\n")


def change_signed_content(signed, output):
    """Change the page count, which the signature covers."""
    data = signed.read_bytes()
    if data.count(b"/Count 1") != 1:
        raise ValueError("The page count was not found exactly once")

    output.write_bytes(data.replace(b"/Count 1", b"/Count 2"))


def make_range_invalid(signed, output):
    """Make the first part of the signed data longer than the file."""
    with pikepdf.open(signed) as pdf:
        field = pdf.Root.AcroForm.Fields[0]
        field.V.ByteRange[1] = HUGE_LENGTH
        pdf.save(output, deterministic_id=True)


def move_field_below_parent(signed, output, loop=False):
    """Put the signature field below another field, which can also be its own child."""
    with pikepdf.open(signed) as pdf:
        form = pdf.Root.AcroForm
        field = form.Fields[0]
        parent = pdf.make_indirect(pikepdf.Dictionary(T="Parent", Kids=[field]))
        if loop:
            parent.Kids.insert(0, parent)

        field.Parent = parent
        form.Fields = [parent]
        pdf.save(output, deterministic_id=True)


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)

    executable = Path(sys.argv[1]).resolve()
    output = Path(sys.argv[2]) if len(sys.argv) == 3 else FIXTURES / "sign"
    output.mkdir(parents=True, exist_ok=True)

    signed = output / "signed.pdf"
    sign(executable, signed)
    add_after_signing(signed, output / "added_later.pdf")
    change_signed_content(signed, output / "changed_content.pdf")
    make_range_invalid(signed, output / "invalid_range.pdf")
    move_field_below_parent(signed, output / "nested.pdf")
    move_field_below_parent(signed, output / "nested_loop.pdf", loop=True)


if __name__ == "__main__":
    main()
