"""Read-only verification of the exported bytes. Python 3.9+, standard library only."""
from pathlib import Path
import hashlib
import json
import re
import sys

base = Path(__file__).resolve().parent

def check(ok, message):
    if not ok:
        raise ValueError(message)

def verify(folder):
    count = 0
    listed = set()
    for line in (folder / "SHA256SUMS.txt").read_text(encoding="utf-8").splitlines():
        digest, name = line.split("  ", 1)
        path = (folder / name).resolve()
        check(folder.resolve() in path.parents and path not in listed, name)
        check(re.fullmatch("[a-f0-9]{64}", digest), name)
        check(hashlib.sha256(path.read_bytes()).hexdigest() == digest, name)
        listed.add(path)
        count += 1
    return count

def main():
    records = json.loads((base / "inventory.json").read_text(encoding="utf-8"))
    seen = set()
    for item in records:
        version = item["version"]
        check(version not in seen and re.fullmatch(r"\d+\.\d+\.\d+(?:-p[1-9]\d*|-dev)?", version), version)
        seen.add(version)
        root = base / "versions" / version
        check(item["path"] == "versions/" + version, version)
        check(root.resolve().parent == (base / "versions").resolve(), version)
        count = verify(root)
        if version == "0.9.14":
            check(item.get("kind") == "profiles" and item["private_build_bytes"] is None, version)
            profiles = root / "source" / "profiles"
            types = {"printer": "machine", "process": "process", "pla": "filament"}
            check({p.stem for p in profiles.glob("*.json")} == types.keys(), version)
            for name, kind in types.items():
                preset = json.loads((profiles / (name + ".json")).read_text(encoding="utf-8"))
                check(preset.get("type") == kind, name)
                check(preset.get("host_type", "moonraker") == "moonraker", name)
                check(not any(re.search(r"host|password|token|api_key|serial|credential", key, re.I)
                              for key in preset if key != "host_type"), name)
        else:
            check(version in (root / "source/CMakeLists.txt").read_text(encoding="utf-8"), version)
        for log in (root / "logs").rglob("*.jsonl"):
            for i, line in enumerate(log.read_text(encoding="utf-8").splitlines(), 1):
                check(json.loads(line)["sample"] == i, str(log))
        print(version, count, "verified files")
    print(len(seen), "milestones. Checksums detect changes relative to this checkout only.")

if __name__ == "__main__":
    try:
        main()
    except (ValueError, KeyError, OSError) as error:
        sys.exit(str(error))

