"""Validate adapter metadata and compatibility evidence without hardware assumptions."""
import json
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]


def check(ok, msg):
    if not ok:
        raise ValueError(msg)


def main():
    ids = set()
    for p in sorted((ROOT / "adapters").glob("*.json")):
        a = json.loads(p.read_text(encoding="utf8"))
        check(set(("id", "label", "package", "backend", "frontend", "renderer", "exit", "player", "arch", "status", "library", "state")) <= a.keys(), "adapter fields: " + p.name)
        check(p.stem == a["id"] and a["id"] not in ids, "adapter id: " + p.name)
        ids.add(a["id"])
        check(a["status"] == "candidate", "stable promotion requires reviewed release policy: " + p.name)
        check(a["package"] in ("overlay", "ports-arm64", "desktop-sh", "desktop-command", "desktop-pythonw"), "unknown package family: " + p.name)
        check((a["backend"], a["exit"]) in [("classic", "pad-chord"), ("desktop", "window-or-pad")], "unknown contract: " + p.name)
    seen = set()
    for r in json.loads((ROOT / "compat/results.json").read_text(encoding="utf8")):
        check(r["adapter"] in ids, "unknown adapter in evidence: " + r.get("adapter", "?"))
        check(all(r.get(k) for k in ("device", "system", "frontend", "runtime", "renderer", "checked", "proof")), "incomplete evidence")
        check(r["evidence"] in ("build-only", "offscreen", "hardware", "external-install"), "invalid evidence level")
        check(isinstance(r["checked"], list) and isinstance(r.get("not_checked"), list), "evidence lists required")
        check(r["result"] in ("candidate", "partial", "failed", "passed"), "unknown result")
        check(r["result"] != "passed" or (r["evidence"] == "external-install" and not r["not_checked"]), "cannot promote partial results")
        key = (r["adapter"], r["device"], r["evidence"])
        check(key not in seen, "duplicate evidence key")
        seen.add(key)
    print("OK: adapters and compatibility evidence")


if __name__ == "__main__":
    main()
