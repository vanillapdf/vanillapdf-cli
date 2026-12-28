#!/usr/bin/env python3
"""Write the damaged PDF files used by the validate tests.

Usage: make_validate_fixtures.py [<output directory>]

The output directory defaults to tests/fixtures/validate. The files are committed, so
this only has to be run to change or add one. The bytes are changed directly, as a PDF
library would repair the files.
"""

import sys
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"


def replace_once(data, old, new):
    if data.count(old) != 1:
        raise ValueError(f"{old} was not found exactly once")

    return data.replace(old, new)


def main():
    if len(sys.argv) > 2:
        sys.exit(__doc__)

    output = Path(sys.argv[1]) if len(sys.argv) == 2 else FIXTURES / "validate"
    output.mkdir(parents=True, exist_ok=True)
    minimal = (FIXTURES / "minimal.pdf").read_bytes()

    # An issue of the whole file
    wrong_size = replace_once(minimal, b"/Size 4", b"/Size 9")
    (output / "wrong_size.pdf").write_bytes(wrong_size)

    # An issue of object 3, which would be after the end of the file
    wrong_offset = replace_once(minimal, b"0000000111", b"0000099999")
    (output / "wrong_offset.pdf").write_bytes(wrong_offset)


if __name__ == "__main__":
    main()
