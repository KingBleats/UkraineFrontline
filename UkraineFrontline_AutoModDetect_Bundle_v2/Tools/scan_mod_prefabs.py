#!/usr/bin/env python3
"""
UkraineFrontline Prefab Auto-Scanner
Scans unpacked Arma Reforger mod/addon directories for .et prefabs (drones, controllers,
warheads, and faction groups) and outputs ready-to-paste JSON arrays
for Configs/UkrainePvPvE/frontline_128_config.json.
"""

import json
import sys
from pathlib import Path

CATEGORIES = {
    "m_aAutoDetectFpvDroneCandidates": ["fpv", "kamikaze", "uav", "drone", "quad", "mavic"],
    "m_aAutoDetectWarheadExplosionCandidates": ["warhead", "explosion", "detonat", "ied"],
    "m_aAutoDetectAirburstCandidates": ["airburst", "spark", "flak", "shrapnel"],
    "m_aAutoDetectSeparatistSquadCandidates": ["group", "fireteam", "squad", "separatist", "militia"],
    "m_aAutoDetectArsenalCandidates": ["controller", "goggles", "tablet", "detector", "battery", "drone", "fpv"],
}


def scan_directory(root_dir: Path) -> dict[str, list[str]]:
    results = {key: [] for key in CATEGORIES}
    for et_path in sorted(root_dir.rglob("*.et")):
        rel_path = et_path.relative_to(root_dir).as_posix()
        lower_path = rel_path.lower()
        for config_key, keywords in CATEGORIES.items():
            if any(word in lower_path for word in keywords):
                results[config_key].append(rel_path)
    return results


def main() -> None:
    if len(sys.argv) < 2:
        print("Usage: python scan_mod_prefabs.py <path_to_mod_folder> [optional_output.json]")
        sys.exit(1)

    target_dir = Path(sys.argv[1]).resolve()
    if not target_dir.exists() or not target_dir.is_dir():
        print(f"Error: Directory not found -> {target_dir}")
        sys.exit(1)

    detected = scan_directory(target_dir)
    output_json = json.dumps(detected, indent=2)

    if len(sys.argv) >= 3:
        out_file = Path(sys.argv[2])
        out_file.write_text(output_json, encoding="utf-8")
        print(f"Saved detected prefab candidates to {out_file}")
    else:
        print(output_json)


if __name__ == "__main__":
    main()
