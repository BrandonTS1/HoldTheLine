"""Generate Hold the Line assets with Nova's Meshy pipeline.

Characters: Gemini concept image, then Meshy image-to-3D + biped rig.
Buildings: Meshy text-to-3D preview + refine.

Uses C:\\LocalAI\\core\\cloud_media.py and keys from C:\\LocalAI\\api_keys.json.
Does not print API keys.
"""

from __future__ import annotations

import argparse
import json
import shutil
import sys
from pathlib import Path

NOVA_CORE = Path(r"C:\LocalAI\core")
sys.path.insert(0, str(NOVA_CORE))

from cloud_media import (  # noqa: E402
    EXPORT_MODEL_DIR,
    IMAGE_DIR,
    generate_image,
    generate_model,
    image_to_rigged_model,
)
from PIL import Image  # noqa: E402

PROJECT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line")
ART_DIR = PROJECT_DIR / "SourceArt"
CONCEPT_DIR = ART_DIR / "Concepts"
UNIT_DIR = ART_DIR / "Units"
BUILDING_DIR = ART_DIR / "Buildings"
LOG_PATH = ART_DIR / "generation_log.json"

CHARACTERS = [
    {
        "name": "continental_regular",
        "prompt": (
            "Full-body game character concept of a Continental Army regular from the American Revolution, 1777. "
            "Adult male soldier standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from hat to shoes. Dark blue wool regimental coat with buff facings, "
            "pewter buttons, white waistcoat, white linen breeches, black gaiters, leather shoes, black felt cocked hat. "
            "Musket slung on the back, not held in the hands. Isolated on a plain light gray studio background, no ground shadow clutter, "
            "no text, no extra people, no scenery. Realistic historical uniform, game-asset reference, even lighting."
        ),
    },
    {
        "name": "british_line_infantry",
        "prompt": (
            "Full-body game character concept of a British Army line infantryman from the American Revolution, 1777. "
            "Adult male soldier standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from hat to shoes. Bright red wool coat with white facings and lace, "
            "white waistcoat, white breeches, black gaiters, leather shoes, black felt cocked hat. "
            "Musket slung on the back, not held in the hands. Isolated on a plain light gray studio background, "
            "no text, no extra people, no scenery. Realistic historical uniform, game-asset reference, even lighting."
        ),
    },
    {
        "name": "continental_militiaman",
        "prompt": (
            "Full-body game character concept of a Continental militiaman worker from the American Revolution. "
            "Adult male laborer standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from head to shoes. Brown hunting shirt, tan waistcoat, homespun trousers, "
            "leather shoes, round felt hat, simple work clothes, no musket in the hands. Isolated on a plain light gray studio background, "
            "no text, no extra people, no scenery. Realistic historical clothing, game-asset reference, even lighting."
        ),
    },
    {
        "name": "british_camp_follower",
        "prompt": (
            "Full-body game character concept of a British army camp follower worker from the American Revolution. "
            "Adult laborer standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from head to shoes. Practical 18th-century work clothes: brown coat, "
            "linen shirt, dark trousers or petticoat, apron, sturdy shoes, simple cap. Isolated on a plain light gray studio background, "
            "no text, no extra people, no scenery. Realistic historical clothing, game-asset reference, even lighting."
        ),
    },
]

BUILDINGS = [
    {
        "name": "continental_headquarters",
        "prompt": (
            "A single isolated 3D game building: American Revolution Continental Army headquarters, a two-story colonial wooden house "
            "with a stone foundation, dark timber, shuttered windows, a small porch, and a flagpole. Complete building, centered, "
            "plain background, no people, no ground plane clutter, game asset."
        ),
    },
    {
        "name": "british_headquarters",
        "prompt": (
            "A single isolated 3D game building: British Army headquarters from the American Revolution, a Georgian brick manor "
            "with white trim, chimneys, sash windows, and a small sentry box. Complete building, centered, plain background, "
            "no people, no ground plane clutter, game asset."
        ),
    },
    {
        "name": "farm",
        "prompt": (
            "A single isolated 3D game building: American Revolution colonial farm, a small timber barn with a fenced crop plot "
            "and hay. Complete farmstead as one object, centered, plain background, no people, game asset."
        ),
    },
    {
        "name": "lumber_camp",
        "prompt": (
            "A single isolated 3D game building: American Revolution lumber camp, a log shed with stacked timber, a sawbuck, "
            "and a woodpile. Complete camp as one object, centered, plain background, no people, game asset."
        ),
    },
    {
        "name": "powder_mill",
        "prompt": (
            "A single isolated 3D game building: American Revolution powder mill, a squat stone mill house with a water wheel, "
            "heavy doors, and powder barrels. Complete building, centered, plain background, no people, game asset."
        ),
    },
    {
        "name": "barracks",
        "prompt": (
            "A single isolated 3D game building: American Revolution wooden barracks, a long single-story timber bunkhouse "
            "with a shingled roof, chimney, and small porch. Complete building, centered, plain background, no people, game asset."
        ),
    },
    {
        "name": "artillery_park",
        "prompt": (
            "A single isolated 3D game building: American Revolution artillery park, an earthwork gun battery with a timber "
            "magazine shed, gabions, and one field cannon. Complete emplacement as one object, centered, plain background, "
            "no people, game asset."
        ),
    },
]


def _ensure_dirs() -> None:
    for path in (ART_DIR, CONCEPT_DIR, UNIT_DIR, BUILDING_DIR):
        path.mkdir(parents=True, exist_ok=True)


def _load_log() -> dict:
    if LOG_PATH.exists():
        try:
            return json.loads(LOG_PATH.read_text(encoding="utf-8"))
        except Exception:
            return {}
    return {}


def _save_log(data: dict) -> None:
    LOG_PATH.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def _extract_saved_path(result: str) -> Path | None:
    text = (result or "").strip()
    for prefix in ("Saved image: ", "Saved 3D model: ", "Saved rigged 3D export: "):
        if text.startswith(prefix):
            first = text[len(prefix) :].split(" and ")[0].strip()
            path = Path(first)
            if path.exists():
                return path
    # Fallback: last existing path-looking token
    for token in text.replace(",", " ").split():
        candidate = Path(token.strip("."))
        if candidate.exists():
            return candidate
    return None


def generate_concepts() -> int:
    _ensure_dirs()
    log = _load_log()
    log.setdefault("concepts", {})
    failed = 0
    for item in CHARACTERS:
        name = item["name"]
        dest = CONCEPT_DIR / f"{name}.png"
        if dest.exists() and dest.stat().st_size > 1000:
            print(f"[concept] already have {dest}", flush=True)
            log["concepts"][name] = str(dest)
            continue
        print(f"[concept] generating {name}...", flush=True)
        result = generate_image(item["prompt"], aspect_ratio="3:4")
        print(f"[concept] {name}: {result}", flush=True)
        src = _extract_saved_path(result)
        if src is None:
            failed += 1
            log["concepts"][name] = {"error": result}
            continue
        Image.open(src).convert("RGB").save(dest, format="PNG")
        log["concepts"][name] = str(dest)
        _save_log(log)
    _save_log(log)
    return failed


def rig_characters() -> int:
    _ensure_dirs()
    log = _load_log()
    log.setdefault("units", {})
    failed = 0
    for item in CHARACTERS:
        name = item["name"]
        concept = CONCEPT_DIR / f"{name}.png"
        glb_dest = UNIT_DIR / f"{name}.glb"
        fbx_dest = UNIT_DIR / f"{name}.fbx"
        if glb_dest.exists() and glb_dest.stat().st_size > 1000:
            print(f"[unit] already have {glb_dest}", flush=True)
            continue
        if not concept.exists():
            print(f"[unit] missing concept for {name}", flush=True)
            failed += 1
            continue
        IMAGE_DIR.mkdir(parents=True, exist_ok=True)
        nova_image = IMAGE_DIR / f"{name}.png"
        Image.open(concept).convert("RGB").save(nova_image, format="PNG")
        print(f"[unit] Meshy image-to-3D + rig {name}...", flush=True)
        result = image_to_rigged_model(
            image_path=str(nova_image),
            name=name,
            rig_type="biped",
            height_meters=1.75,
        )
        print(f"[unit] {name}: {result}", flush=True)
        copied = []
        for src in (EXPORT_MODEL_DIR / f"{name}.glb", EXPORT_MODEL_DIR / f"{name}.fbx", EXPORT_MODEL_DIR / f"{name}_unrigged.glb"):
            if src.exists():
                dest = UNIT_DIR / src.name
                shutil.copy2(src, dest)
                copied.append(str(dest))
        if not copied:
            failed += 1
            log["units"][name] = {"error": result}
        else:
            log["units"][name] = {"result": result, "files": copied}
        _save_log(log)
    return failed


def generate_buildings() -> int:
    _ensure_dirs()
    log = _load_log()
    log.setdefault("buildings", {})
    failed = 0
    for item in BUILDINGS:
        name = item["name"]
        dest = BUILDING_DIR / f"{name}.glb"
        if dest.exists() and dest.stat().st_size > 1000:
            print(f"[building] already have {dest}", flush=True)
            continue
        print(f"[building] Meshy text-to-3D {name}...", flush=True)
        result = generate_model(item["prompt"])
        print(f"[building] {name}: {result}", flush=True)
        src = _extract_saved_path(result)
        if src is None:
            failed += 1
            log["buildings"][name] = {"error": result}
            _save_log(log)
            continue
        shutil.copy2(src, dest)
        log["buildings"][name] = {"result": result, "file": str(dest), "source": str(src)}
        _save_log(log)
    return failed


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("stage", choices=["concepts", "units", "buildings", "all"])
    args = parser.parse_args()
    _ensure_dirs()
    failed = 0
    if args.stage in {"concepts", "all"}:
        failed += generate_concepts()
    if args.stage in {"units", "all"}:
        failed += rig_characters()
    if args.stage in {"buildings", "all"}:
        failed += generate_buildings()
    print(f"DONE failed={failed}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
