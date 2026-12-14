"""Generate a .def file from `dumpbin /exports UE4SS.dll` output.

Usage:
    dumpbin /exports UE4SS.dll > exports.txt
    python make_import_lib.py exports.txt UE4SS.def
    lib /def:UE4SS.def /out:UE4SS.lib /machine:x64
"""

import re
import sys

LINE = re.compile(r"^\s+\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S.*?)\s*$")


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2

    src, dst = sys.argv[1], sys.argv[2]
    names = []
    seen = set()

    with open(src, "r", encoding="utf-8", errors="replace") as f:
        for line in f:
            m = LINE.match(line)
            if not m:
                continue
            name = m.group(1)
            if name in seen:
                continue
            seen.add(name)
            names.append(name)

    with open(dst, "w", encoding="ascii", errors="replace") as f:
        f.write("LIBRARY UE4SS\n")
        f.write("EXPORTS\n")
        for name in names:
            f.write(name + "\n")

    print(f"wrote {len(names)} symbols to {dst}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
