#!/usr/bin/env python3
"""Write the PDF file used by the rotate tests.

Usage: make_rotate_fixtures.py [<output directory>]

The output directory defaults to tests/fixtures. The file is committed, so this only
has to be run to change it. Needs pikepdf (pip install pikepdf).
"""

import sys
from pathlib import Path

import pikepdf

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"


def write_inherited_rotation(path):
    """Write a document whose only page inherits its rotation from the page tree."""
    with pikepdf.new() as pdf:
        pdf.add_blank_page()
        pdf.Root.Pages.Rotate = 90
        pdf.save(path, static_id=True)


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)

    output = Path(sys.argv[1]) if len(sys.argv) == 2 else FIXTURES
    write_inherited_rotation(output / "inherited_rotation.pdf")


if __name__ == "__main__":
    main()
