"""Verify the pinned source and retained controller copies. Read-only, offline, Python 3.9+."""
from pathlib import Path, PurePosixPath
from collections import Counter
import json
import subprocess
import sys

HERE = Path(__file__).resolve().parent
UPSTREAM = HERE / "upstream"
ROOT = HERE.parents[2]
LINK = UPSTREAM.relative_to(ROOT).as_posix()


def need(condition, message):
    if not condition:
        raise ValueError(message)


def git(path, *args):
    data = subprocess.check_output(
        ["git", "-C", str(path), *args], stderr=subprocess.PIPE
    )
    return data if args[0] == "cat-file" else data.rstrip(b"\n")


def blobs(path, rev):
    result = {}
    for item in git(path, "ls-tree", "-rz", rev).split(b"\0"):
        if not item:
            continue
        info, name = item.split(b"\t", 1)
        mode, kind, oid = info.decode().split()
        need(kind == "blob" and mode in ("100644", "100755"), "Unexpected upstream entry")
        result[name.decode()] = oid
    return result


def main():
    data = json.loads((HERE / "inventory.json").read_text(encoding="utf-8"))
    version = data["commit"]
    need((UPSTREAM / ".git").exists(), "Initialize the upstream submodule first. See README.md.")
    need(git(ROOT, "ls-files", "--stage", "--", LINK).split()[:2] ==
         [b"160000", version.encode()], "ToyBox-Riot submodule pin differs")
    need(git(ROOT, "config", "-f", ".gitmodules", "submodule.tuorum-info.url").decode()
         == data["repository"], "Submodule URL differs")
    need(git(UPSTREAM, "rev-parse", "HEAD").decode() == version, "Unexpected upstream HEAD")
    need(not git(UPSTREAM, "status", "--porcelain"), "Local changes in upstream")
    actual = blobs(UPSTREAM, version)
    expected = {r["path"]: r["object"] for r in data["files"]}
    need(len(data["files"]) == len(expected) and actual == expected, "Source inventory differs")
    counts = Counter()
    for record in data["files"]:
        other = record["existing"]
        status = "upstream"
        if other:
            path = PurePosixPath(other)
            need(not path.is_absolute() and ".." not in path.parts, "Bad comparison path")
            target = (HERE.parent / other).relative_to(ROOT).as_posix()
            original = git(UPSTREAM, "cat-file", "blob", record["object"])
            retained = git(ROOT, "cat-file", "blob", "HEAD:" + target)
            if git(ROOT, "rev-parse", "HEAD:" + target).decode() == record["object"]:
                status = "identical"
            else:
                need(original.replace(b"\r\n", b"\n") == retained.replace(b"\r\n", b"\n"),
                     "Existing file differs beyond line endings: " + other)
                status = "line-endings"
        need(status == record["comparison"], "Comparison changed: " + record["path"])
        counts[status] += 1
    print(f"Verified {len(actual)} files at {version}")
    print(f"{counts['identical']} identical, {counts['line-endings']} differing only in line endings,"
          f" {counts['upstream']} available through the submodule")


if __name__ == "__main__":
    try:
        main()
    except (KeyError, OSError, ValueError, subprocess.CalledProcessError) as error:
        sys.exit(str(error))
