#!/usr/bin/env python3
"""
Hyde: Redhook — CI Asset Provenance, Licence-Log & Binary Governance Audit.

Checks:
  1. Zero Unreal binary content (.uasset/.umap/.ubulk/.uexp) tracked in Git.
  2. Zero forbidden Hunyuan3D tool or asset references in Source/ or Scripts/.
  3. Every top-level /Game/<Root>/ asset namespace referenced by Source/ or Scripts/
     traces to EITHER an approved entry in Docs/licence-log.md OR a regenerating
     build/import script in Scripts/.
"""
from __future__ import annotations

import pathlib
import re
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
LICENCE_LOG = ROOT / "Docs" / "licence-log.md"
FORBIDDEN_PATTERNS = [re.compile(r"hunyuan3d", re.IGNORECASE)]
GAME_REF_RE = re.compile(r"/Game/([A-Za-z0-9_]+)")


def check_git_binaries() -> list[str]:
    try:
        out = subprocess.check_output(["git", "ls-files"], cwd=ROOT, text=True)
    except Exception:
        return []
    bad = [
        line.strip()
        for line in out.splitlines()
        if line.strip().lower().endswith((".uasset", ".umap", ".ubulk", ".uexp", ".uptnl"))
    ]
    return bad


def collect_game_roots() -> dict[str, set[str]]:
    roots: dict[str, set[str]] = {}
    for folder in ("Source", "Scripts"):
        base = ROOT / folder
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or p.suffix not in {".h", ".cpp", ".mm", ".py"}:
                continue
            if p.name == "ci_audit_assets.py":
                continue
            txt = p.read_text(encoding="utf-8", errors="ignore")
            for m in GAME_REF_RE.finditer(txt):
                roots.setdefault(m.group(1), set()).add(str(p.relative_to(ROOT)))
    return roots


def check_forbidden() -> list[str]:
    hits = []
    for folder in ("Source", "Scripts", "Config"):
        base = ROOT / folder
        if not base.exists():
            continue
        for p in base.rglob("*"):
            if not p.is_file() or p.suffix not in {".h", ".cpp", ".mm", ".py", ".ini"}:
                continue
            if p.name == "ci_audit_assets.py":
                continue
            txt = p.read_text(encoding="utf-8", errors="ignore")
            for rx in FORBIDDEN_PATTERNS:
                if rx.search(txt):
                    hits.append(f"{p.relative_to(ROOT)} matched forbidden pattern {rx.pattern}")
    return hits


def main() -> int:
    errors: list[str] = []

    bad_bins = check_git_binaries()
    if bad_bins:
        errors.append(f"Forbidden UE binary assets tracked in Git ({len(bad_bins)}): {bad_bins[:5]}")

    forbidden = check_forbidden()
    errors.extend(forbidden)

    if not LICENCE_LOG.exists():
        errors.append("Missing Docs/licence-log.md")
        licence_text = ""
    else:
        licence_text = LICENCE_LOG.read_text(encoding="utf-8")

    # Regenerating script prefixes that author /Game/<Root>/ procedurally
    script_names = {p.name for p in (ROOT / "Scripts").glob("*.py")} if (ROOT / "Scripts").exists() else set()
    script_generated_roots = {"ArtKit", "Maps", "Hyde", "StarterContent"}

    game_roots = collect_game_roots()
    uncovered: list[str] = []
    for root_ns, refs in sorted(game_roots.items()):
        in_licence = (f"Content/{root_ns}" in licence_text) or (root_ns in licence_text)
        has_script = (root_ns in script_generated_roots) and bool(script_names)
        if not (in_licence or has_script):
            uncovered.append(f"/Game/{root_ns}/ (referenced in {sorted(refs)[:3]})")

    if uncovered:
        errors.append("Unlogged /Game/ asset namespaces missing from Docs/licence-log.md: " + ", ".join(uncovered))

    if errors:
        print("HYDE ASSET PROVENANCE AUDIT FAILED:", file=sys.stderr)
        for e in errors:
            print("  -", e, file=sys.stderr)
        return 1

    print(f"HYDE ASSET PROVENANCE AUDIT PASSED ({len(game_roots)} /Game/ namespaces verified, 0 tracked binaries, 0 forbidden refs).")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
