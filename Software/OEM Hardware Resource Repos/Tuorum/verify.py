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


def check_derivative(inventory):
    item = inventory["research_copy"]
    path = "redacted/esp12f-research-redacted.bin"
    check(item["path"] == path, "Unexpected research copy path")
    folder = HERE / "redacted"
    check({p.name for p in folder.iterdir()} == {Path(path).name, "README.md", "layout.json"},
          "Extra or missing redacted files")
    data = local(HERE, path).read_bytes()
    check(len(data) == item["bytes"] == 4194304 and sha256(data).hexdigest() == item["sha256"],
          "Research copy size or SHA-256 mismatch")
    manifest = local(HERE, "redacted/layout.json").read_bytes()
    check(sha256(manifest).hexdigest() == item["layout_sha256"], "Unexpected layout file")
    info = json.loads(manifest)
    check(info["sha256"] == item["sha256"] and info["bytes"] == len(data)
          and info["fill_byte"] == 255, "Inconsistent research copy metadata")
    allowed = [(0x10, 0xE10), (0x1010, 0x6D670), (0x6D678, 0x6D7D8), (0x6D7E0, 0x7432C)]
    cursor = total = 0
    for start, end in info["retained_ranges"]:
        check(cursor <= start < end and any(lo <= start and end <= hi for lo, hi in allowed),
              "Invalid retained range")
        check(data.count(b"\xff", cursor, start) == start - cursor, "Unexpected gap contents")
        total += end - start
        cursor = end
    check(total == info["retained_bytes"] == 452186, "Unexpected retained byte count")
    check(data.count(b"\xff", cursor) == len(data) - cursor, "Unexpected bytes after code")
    print("Verified the redacted ESP12F research copy and every excluded byte range.")


def main():
    inventory = json.loads((HERE / "inventory.json").read_text(encoding="utf-8"))
    rows = {row["path"]: row for row in inventory["files"]}
    check(len(rows) == len(inventory["files"]) == 22, "Expected 22 unique source entries")
    excluded = {name for name, row in rows.items() if row["included"] is False}
    check(excluded == {OMITTED}, "Unexpected exclusion list")
    check(inventory["research_copy"]["source"] == OMITTED
          and inventory["research_copy"]["sha256"] != rows[OMITTED]["sha256"],
          "Unexpected source for the redacted binary")
    check(not any(HERE.rglob(PurePosixPath(OMITTED).name)), "Original capture must be excluded")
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
    check_derivative(inventory)
    print("The original ESP12F capture remains excluded.")


if __name__ == "__main__":
    try:
        main()
    except (KeyError, OSError, TypeError, ValueError) as exc:
        sys.exit(f"Verification failed: {exc}")
