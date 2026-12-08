import json
import sys
from pathlib import Path

KEYWORDS = {
    "fpv_drones": ["fpv", "kamikaze", "uav", "drone"],
    "recon_drones": ["recon", "isr", "mavic", "quad", "scout"],
    "ew_jammers": ["jammer", "ew", "electronic", "warfare"],
    "casevac": ["casevac", "medevac", "ambul", "medic"],
}

def scan_prefabs(root_dir: Path) -> dict[str, list[str]]:
    found = {k: [] for k in KEYWORDS}
    for et_file in root_dir.rglob("*.et"):
        rel_posix = et_file.relative_to(root_dir).as_posix()
        lower_path = rel_posix.lower()
        for category, words in KEYWORDS.items():
            if any(w in lower_path for w in words):
                found[category].append(rel_posix)
    return found

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python find_mod_prefabs.py <path_to_extracted_mod_or_addons>")
        sys.exit(1)

    target = Path(sys.argv[1])
    results = scan_prefabs(target)
    print(json.dumps(results, indent=2))
