"""Check the bundled tuorum snapshot in a Git checkout or an extracted ZIP. Python 3.9+."""
from collections import Counter
from hashlib import sha256
import json
from pathlib import Path, PurePosixPath
import sys

HERE = Path(__file__).resolve().parent
SOURCE = HERE / "source"
OMITTED = "Wifi Module/toybox-wifimodule-esp12f-rom.bin"


def check(condition, message):
    if not condition:
        raise ValueError(message)


def local(root, name):
    path = PurePosixPath(name)
    check(not path.is_absolute() and ".." not in path.parts and "\\" not in name
          and ":" not in name, f"Invalid path: {name}")
    target = (root / path).resolve()
    check(target.is_relative_to(root), f"Path outside snapshot: {name}")
    return target


def main():
    inventory = json.loads((HERE / "inventory.json").read_text(encoding="utf-8"))
    rows = {row["path"]: row for row in inventory["files"]}
    check(len(rows) == len(inventory["files"]) == 22, "Expected 22 unique source entries")
    excluded = {name for name, row in rows.items() if row["included"] is False}
    check(excluded == {OMITTED}, "Unexpected exclusion list")
    expected = set(rows) - excluded
    actual = {p.relative_to(SOURCE).as_posix() for p in SOURCE.rglob("*") if p.is_file()}
    check(expected == actual, f"Missing or extra files: {sorted(expected ^ actual)}")
    counts = Counter()
    for name in sorted(expected):
        row = rows[name]
        data = local(SOURCE, name).read_bytes()
        check(len(data) == row["bytes"] and sha256(data).hexdigest() == row["sha256"],
              f"Size or SHA-256 mismatch: {name}")
        if row["existing"]:
            # Git for Windows may translate line endings in the older directory.
            other = local(HERE.parent, row["existing"]).read_bytes()
            if name.endswith((".txt", ".h")):
                data = data.replace(b"\r\n", b"\n")
                other = other.replace(b"\r\n", b"\n")
            check(data == other, f"Older controller reference differs: {name}")
            counts["existing"] += 1
    check(counts["existing"] == 8, "Expected eight older controller references")
    print(f"Verified {len(expected)} bundled files against SHA-256.")
    print("Checked 8 older controller files, allowing text line-ending differences.")
    print("The full ESP12F capture is intentionally excluded.")


if __name__ == "__main__":
    try:
        main()
    except (KeyError, OSError, TypeError, ValueError) as exc:
        sys.exit(f"Verification failed: {exc}")
