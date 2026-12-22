#!/usr/bin/env python3
"""Write the signed PDF files used by the sign verify tests.

Usage: make_sign_fixtures.py <vanillapdf-cli executable> [<output directory>]

The output directory defaults to tests/fixtures/sign. The files are committed,
so this only has to be run to change or add one. Signing records the current
time, so every run writes different files.
"""

import re
import subprocess
import sys
from pathlib import Path

FIXTURES = Path(__file__).resolve().parent.parent / "tests" / "fixtures"

# Far more than any of the files has
HUGE_LENGTH = b"9000000000000"


def sign(executable, output):
    """Sign the minimal document with the test key and return the signed file."""
    subprocess.run(
        [executable, "sign", "add", FIXTURES / "minimal.pdf", "-o", output, "-k", FIXTURES / "test.p12"],
        check=True)
    return output.read_bytes()


def add_after_signing(data):
    """Add to the end of the file, which the signature does not cover."""
    return data + b"\n% added later\n"


def change_signed_content(data):
    """Change the page count, which the signature covers."""
    return replace_once(rb"/Count 1", b"/Count 2", data)


def make_range_invalid(data):
    """Make the first part of the signed data longer than the file."""
    return replace_once(rb"(/ByteRange\s*\[\s*0\s+)\d+", rb"\g<1>" + HUGE_LENGTH, data)


def replace_once(pattern, replacement, data):
    result, count = re.subn(pattern, replacement, data)
    if count != 1:
        raise ValueError(f"{pattern} was found {count} times instead of once")
    return result


def main():
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)

    executable = Path(sys.argv[1]).resolve()
    output = Path(sys.argv[2]) if len(sys.argv) == 3 else FIXTURES / "sign"
    output.mkdir(parents=True, exist_ok=True)

    signed = sign(executable, output / "signed.pdf")
    (output / "added_later.pdf").write_bytes(add_after_signing(signed))
    (output / "changed_content.pdf").write_bytes(change_signed_content(signed))
    (output / "invalid_range.pdf").write_bytes(make_range_invalid(signed))


if __name__ == "__main__":
    main()
