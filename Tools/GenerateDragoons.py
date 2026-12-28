"""Generate Hold the Line cavalry horse and dragoon riders with Meshy.

Does not print API keys or signed URLs.
"""

from __future__ import annotations

import json
import shutil
import sys
from pathlib import Path

from PIL import Image

NOVA_CORE = Path(r"C:\LocalAI\core")
sys.path.insert(0, str(NOVA_CORE))

from cloud_media import (  # noqa: E402
    EXPORT_MODEL_DIR,
    IMAGE_DIR,
    MESHY_IMAGE_URL,
    MESHY_RIGGING_URL,
    _download,
    _http,
    _json_body,
    _key,
    _meshy_create,
    _meshy_wait,
    generate_image,
)

PROJECT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line")
ART_DIR = PROJECT_DIR / "SourceArt"
CONCEPT_DIR = ART_DIR / "Concepts"
UNIT_DIR = ART_DIR / "Units"
ANIM_DIR = UNIT_DIR / "Anims"
LOG_PATH = ART_DIR / "dragoon_generation.json"
ANIM_URL = "https://api.meshy.ai/openapi/v1/animations"

ASSETS = [
    {
        "name": "cavalry_horse",
        "rig_type": "quadruped",
        "height_meters": 1.7,
        "aspect": "4:3",
        "prompt": (
            "A single isolated 18th-century cavalry horse standing in a clean side three-quarter view, "
            "all four legs visible, head raised, no rider, no saddle clutter beyond a simple leather saddle and bridle. "
            "Dark bay coat, black mane and tail. Entire horse visible from ears to hooves. "
            "Plain light gray studio background, no text, no people, no scenery, game-asset reference, even lighting."
        ),
    },
    {
        "name": "continental_light_dragoon",
        "rig_type": "biped",
        "height_meters": 1.75,
        "aspect": "3:4",
        "prompt": (
            "Full-body game character concept of a Continental Light Dragoon from the American Revolution, 1777. "
            "Adult male cavalryman standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from helmet to boots. Dark blue short cavalry jacket, leather helmet with crest, "
            "buff breeches, tall black riding boots, saber belt. No horse. Isolated on a plain light gray studio background, "
            "no text, no extra people, no scenery. Realistic historical uniform, game-asset reference, even lighting."
        ),
    },
    {
        "name": "british_dragoon",
        "rig_type": "biped",
        "height_meters": 1.75,
        "aspect": "3:4",
        "prompt": (
            "Full-body game character concept of a British Dragoon from the American Revolution, 1777. "
            "Adult male cavalryman standing in a clean A-pose, feet apart, arms slightly away from the body, empty open hands, "
            "facing the camera, entire body visible from helmet to boots. Scarlet short cavalry jacket, black leather helmet, "
            "white breeches, tall black riding boots, saber belt. No horse. Isolated on a plain light gray studio background, "
            "no text, no extra people, no scenery. Realistic historical uniform, game-asset reference, even lighting."
        ),
    },
]

HORSE_ANIMS = {
    "idle": 1155,
    "walk": 1174,
    "canter": 1152,
}
RIDER_ANIMS = {
    "idle": 0,
    "sit": 33,
}


def load_log() -> dict:
    if LOG_PATH.exists():
        try:
            return json.loads(LOG_PATH.read_text(encoding="utf-8"))
        except Exception:
            return {}
    return {}


def save_log(data: dict) -> None:
    LOG_PATH.write_text(json.dumps(data, indent=2) + "\n", encoding="utf-8")


def extract_saved_path(result: str) -> Path | None:
    text = (result or "").strip()
    if text.startswith("Saved image: "):
        first = text[len("Saved image: ") :].split(" and ")[0].strip()
        path = Path(first)
        if path.exists():
            return path
    for token in text.replace(",", " ").split():
        candidate = Path(token.strip("."))
        if candidate.exists():
            return candidate
    return None


def image_data_uri(path: Path) -> str:
    raw = path.read_bytes()
    suffix = path.suffix.lower()
    mime = "image/png" if suffix == ".png" else "image/jpeg"
    import base64

    return f"data:{mime};base64,{base64.b64encode(raw).decode('ascii')}"


def generate_concepts(log: dict) -> int:
    CONCEPT_DIR.mkdir(parents=True, exist_ok=True)
    log.setdefault("concepts", {})
    failed = 0
    for item in ASSETS:
        name = item["name"]
        dest = CONCEPT_DIR / f"{name}.png"
        if dest.exists() and dest.stat().st_size > 1000:
            print(f"[concept] already have {dest.name}", flush=True)
            log["concepts"][name] = str(dest)
            continue
        print(f"[concept] generating {name}...", flush=True)
        result = generate_image(item["prompt"], aspect_ratio=item["aspect"])
        print(f"[concept] {name}: {result}", flush=True)
        src = extract_saved_path(result)
        if src is None:
            failed += 1
            log["concepts"][name] = {"error": result}
            save_log(log)
            continue
        Image.open(src).convert("RGB").save(dest, format="PNG")
        log["concepts"][name] = str(dest)
        save_log(log)
    return failed


def rig_asset(key: str, item: dict, log: dict) -> int:
    name = item["name"]
    concept = CONCEPT_DIR / f"{name}.png"
    glb_dest = UNIT_DIR / f"{name}.glb"
    fbx_dest = UNIT_DIR / f"{name}.fbx"
    log.setdefault("units", {})
    if glb_dest.exists() and glb_dest.stat().st_size > 1000 and log.get("units", {}).get(name, {}).get("rig_task_id"):
        print(f"[unit] already have {name}", flush=True)
        return 0
    if not concept.exists():
        print(f"[unit] missing concept for {name}", flush=True)
        return 1

    IMAGE_DIR.mkdir(parents=True, exist_ok=True)
    nova_image = IMAGE_DIR / f"{name}.png"
    Image.open(concept).convert("RGB").save(nova_image, format="PNG")

    payload = {
        "ai_model": "latest",
        "should_texture": True,
        "enable_pbr": True,
        "should_remesh": True,
        "target_polycount": 30000,
        "image_url": image_data_uri(nova_image),
    }
    if item["rig_type"] == "biped":
        payload["pose_mode"] = "a-pose"

    print(f"[unit] Meshy image-to-3D {name}...", flush=True)
    gen_id, status, detail = _meshy_create(key, payload, url=MESHY_IMAGE_URL)
    if not gen_id:
        print(f"[unit] {name} image-to-3D failed ({status})", flush=True)
        log["units"][name] = {"error": f"image-to-3d {status}"}
        save_log(log)
        return 1

    gen_done, error = _meshy_wait(key, gen_id, timeout_sec=600, url=MESHY_IMAGE_URL, label="Meshy 3D")
    if gen_done is None:
        print(f"[unit] {name} image-to-3D wait failed", flush=True)
        log["units"][name] = {"error": error, "image_task_id": gen_id}
        save_log(log)
        return 1

    print(f"[unit] Meshy rigging {name} ({item['rig_type']})...", flush=True)
    rig_id, rig_status, rig_detail = _meshy_create(
        key,
        {
            "input_task_id": gen_id,
            "animation_type": item["rig_type"],
            "height_meters": item["height_meters"],
        },
        url=MESHY_RIGGING_URL,
    )
    if not rig_id:
        print(f"[unit] {name} rigging failed to start ({rig_status})", flush=True)
        raw_glb = ((gen_done.get("model_urls") or {}).get("glb")) or ""
        if raw_glb:
            _download(raw_glb, UNIT_DIR / f"{name}_unrigged.glb")
        log["units"][name] = {"error": "rig start failed", "image_task_id": gen_id}
        save_log(log)
        return 1

    rig_done, rig_error = _meshy_wait(key, rig_id, timeout_sec=600, url=MESHY_RIGGING_URL, label="Meshy Rig")
    if rig_done is None:
        print(f"[unit] {name} rigging wait failed", flush=True)
        log["units"][name] = {"error": rig_error, "image_task_id": gen_id, "rig_task_id": rig_id}
        save_log(log)
        return 1

    result = rig_done.get("result") or {}
    EXPORT_MODEL_DIR.mkdir(parents=True, exist_ok=True)
    saved = []
    glb_url = result.get("rigged_character_glb_url") or ""
    fbx_url = result.get("rigged_character_fbx_url") or ""
    if glb_url:
        _download(glb_url, glb_dest)
        saved.append(str(glb_dest))
    if fbx_url:
        _download(fbx_url, fbx_dest)
        saved.append(str(fbx_dest))
    if not saved:
        print(f"[unit] {name} rig returned no files", flush=True)
        log["units"][name] = {"error": "no rigged files", "image_task_id": gen_id, "rig_task_id": rig_id}
        save_log(log)
        return 1

    log["units"][name] = {
        "image_task_id": gen_id,
        "rig_task_id": rig_id,
        "files": saved,
    }
    save_log(log)
    print(f"[unit] saved {name} files={len(saved)}", flush=True)
    return 0


def wait_anim(key: str, task_id: str, timeout_sec: int = 300) -> dict:
    headers = {"Authorization": f"Bearer {key}"}
    import time

    deadline = time.time() + timeout_sec
    while time.time() < deadline:
        status, raw = _http("GET", f"{ANIM_URL}/{task_id}", headers, timeout=60)
        body = _json_body(raw)
        state = str(body.get("status") or "")
        if state == "SUCCEEDED":
            return body
        if state in {"FAILED", "CANCELED"}:
            raise RuntimeError(f"animation {task_id} {state}")
        time.sleep(4)
    raise RuntimeError(f"animation {task_id} timed out")


def download_anims(key: str, log: dict) -> int:
    ANIM_DIR.mkdir(parents=True, exist_ok=True)
    headers = {"Authorization": f"Bearer {key}", "Content-Type": "application/json"}
    failed = 0
    jobs = [("cavalry_horse", HORSE_ANIMS), ("continental_light_dragoon", RIDER_ANIMS), ("british_dragoon", RIDER_ANIMS)]
    for unit_name, actions in jobs:
        rig_id = str((log.get("units") or {}).get(unit_name, {}).get("rig_task_id") or "")
        if not rig_id:
            print(f"[anim] missing rig for {unit_name}", flush=True)
            failed += 1
            continue
        for action_name, action_id in actions.items():
            dest = ANIM_DIR / f"{unit_name}_{action_name}.fbx"
            if dest.exists() and dest.stat().st_size > 1000:
                print(f"[anim] already have {dest.name}", flush=True)
                continue
            status, raw = _http(
                "POST",
                ANIM_URL,
                headers,
                {"rig_task_id": rig_id, "action_id": action_id},
                timeout=60,
            )
            body = _json_body(raw)
            task_id = str(body.get("result") or body.get("id") or "")
            print(f"[anim] {unit_name} {action_name} create={status} task={bool(task_id)}", flush=True)
            if not task_id:
                failed += 1
                continue
            try:
                done = wait_anim(key, task_id)
            except Exception as exc:
                print(f"[anim] {unit_name} {action_name} {exc}", flush=True)
                failed += 1
                continue
            result = done.get("result") if isinstance(done.get("result"), dict) else {}
            fbx_url = str(result.get("animation_fbx_url") or "")
            if not fbx_url:
                failed += 1
                print(f"[anim] {unit_name} {action_name} missing fbx", flush=True)
                continue
            _download(fbx_url, dest)
            print(f"[anim] saved {dest.name} ({dest.stat().st_size} bytes)", flush=True)
    return failed


def main() -> int:
    UNIT_DIR.mkdir(parents=True, exist_ok=True)
    key = _key("meshy_api_key")
    if not key:
        print("Meshy key missing")
        return 1

    log = load_log()
    failed = generate_concepts(log)
    save_log(log)
    for item in ASSETS:
        failed += rig_asset(key, item, log)
    failed += download_anims(key, log)
    print(f"DONE failed={failed}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
