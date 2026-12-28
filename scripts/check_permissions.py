#!/usr/bin/env python3
"""Check the user access permissions of an encrypted PDF file. Used by the encrypt tests.

Usage: check_permissions.py <PDF file> [<permission> ...]

The permissions have the names of "encrypt add --allow". Fails unless exactly these are
granted. The /P entry is never encrypted, so no password is needed.
"""

import re
import sys
from pathlib import Path

# The bits of ISO 32000, Table 22, which counts them from 1
PERMISSION_BITS = {
    "print": 3,
    "modify": 4,
    "copy": 5,
    "annotate": 6,
    "fill-forms": 9,
    "extract": 10,
    "assemble": 11,
    "print-high": 12,
}


def read_permissions(path):
    """Return the names of the permissions that the file grants."""
    entries = re.findall(rb"/P (-?\d+)", path.read_bytes())
    if len(entries) != 1:
        sys.exit(f"Found {len(entries)} /P entries instead of one")

    value = int(entries[0])
    return {name for name, bit in PERMISSION_BITS.items() if value & (1 << (bit - 1))}


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)

    expected = set(sys.argv[2:])
    granted = read_permissions(Path(sys.argv[1]))
    if granted != expected:
        sys.exit(f"Granted: {sorted(granted)}, expected: {sorted(expected)}")


if __name__ == "__main__":
    main()
