"""Generate and remesh a Hold the Line field gun with Nova's Meshy pipeline.

Does not print API keys.
"""

from __future__ import annotations

import json
import shutil
import sys
from pathlib import Path

NOVA_CORE = Path(r"C:\LocalAI\core")
sys.path.insert(0, str(NOVA_CORE))

from cloud_media import (  # noqa: E402
    _download,
    _http,
    _json_body,
    _key,
    _meshy_create,
    _meshy_wait,
    generate_model,
)

PROJECT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line")
UNIT_DIR = PROJECT_DIR / "SourceArt" / "Units"
LOG_PATH = PROJECT_DIR / "SourceArt" / "field_gun_generation.json"
REMESH_URL = "https://api.meshy.ai/openapi/v1/remesh"
LIST_URL = "https://api.meshy.ai/openapi/v2/tasks?type=text-to-3d&page_size=50"
PROMPT = (
    "A single isolated 3D game asset: American Revolution bronze field cannon on a wooden two-wheel carriage. "
    "Long dark bronze barrel, wooden trail, iron fittings, two large wooden spoked wheels. "
    "Complete field gun as one object, centered, plain background, no people, no ground plane, game asset."
)
NEEDLE = "american revolution bronze field cannon"


def extract_saved_path(result: str) -> Path | None:
    text = (result or "").strip()
    for prefix in ("Saved 3D model: ",):
        if text.startswith(prefix):
            first = text[len(prefix) :].split(" and ")[0].strip()
            path = Path(first)
            if path.exists():
                return path
    for token in text.replace(",", " ").split():
        candidate = Path(token.strip("."))
        if candidate.exists():
            return candidate
    return None


def list_tasks(key: str) -> list[dict]:
    status, raw = _http("GET", LIST_URL, {"Authorization": f"Bearer {key}"}, timeout=60)
    if status != 200:
        raise RuntimeError(f"Could not list Meshy tasks ({status})")
    body = _json_body(raw)
    if isinstance(body, list):
        return body
    if isinstance(body, dict):
        for field in ("data", "result", "tasks"):
            value = body.get(field)
            if isinstance(value, list):
                return value
    return []


def match_refine_task(tasks: list[dict]) -> str:
    preview_ids = []
    for task in tasks:
        if str(task.get("status") or "") != "SUCCEEDED":
            continue
        payload = task.get("input") if isinstance(task.get("input"), dict) else {}
        prompt = str(payload.get("prompt") or task.get("prompt") or "").lower()
        mode = str(payload.get("mode") or task.get("mode") or "")
        if mode == "preview" and NEEDLE in prompt:
            preview_ids.append(str(task.get("id") or ""))
    for task in tasks:
        if str(task.get("status") or "") != "SUCCEEDED":
            continue
        payload = task.get("input") if isinstance(task.get("input"), dict) else {}
        mode = str(payload.get("mode") or task.get("mode") or "")
        preview_id = str(payload.get("preview_task_id") or "")
        if mode == "refine" and preview_id in preview_ids:
            return str(task.get("id") or "")
    return preview_ids[0] if preview_ids else ""


def remesh(key: str, task_id: str, dest: Path) -> None:
    print(f"[field-gun] remesh from task {task_id}...", flush=True)
    remesh_id, status, detail = _meshy_create(
        key,
        {
            "input_task_id": task_id,
            "target_formats": ["glb"],
            "topology": "triangle",
            "target_polycount": 25000,
            "origin_at": "bottom",
        },
        url=REMESH_URL,
    )
    if not remesh_id:
        raise RuntimeError(f"Remesh could not start ({status}). {detail}".strip())
    done, error = _meshy_wait(key, remesh_id, timeout_sec=600, url=REMESH_URL, label="Remesh field gun")
    if done is None:
        raise RuntimeError(error)
    model_url = ((done.get("model_urls") or {}).get("glb")) or ""
    if not model_url:
        raise RuntimeError("Remesh finished with no GLB")
    dest.parent.mkdir(parents=True, exist_ok=True)
    _download(model_url, dest)
    print(f"[field-gun] saved {dest} ({dest.stat().st_size} bytes)", flush=True)


def main() -> int:
    UNIT_DIR.mkdir(parents=True, exist_ok=True)
    dest = UNIT_DIR / "field_gun.glb"
    log: dict = {}
    print("[field-gun] Meshy text-to-3D...", flush=True)
    result = generate_model(PROMPT)
    print(f"[field-gun] generate: {result}", flush=True)
    src = extract_saved_path(result)
    if src is None:
        log["error"] = result
        LOG_PATH.write_text(json.dumps(log, indent=2) + "\n", encoding="utf-8")
        return 1

    high_poly = UNIT_DIR / "field_gun_highpoly.glb"
    shutil.copy2(src, high_poly)
    key = _key("meshy_api_key")
    try:
        task_id = match_refine_task(list_tasks(key))
        if not task_id:
            raise RuntimeError("No succeeded Meshy task matched the field gun")
        remesh(key, task_id, dest)
        log = {"task_id": task_id, "file": str(dest), "high_poly": str(high_poly), "bytes": dest.stat().st_size}
    except Exception as exc:
        print(f"[field-gun] remesh failed, keeping generated GLB: {exc}", flush=True)
        shutil.copy2(src, dest)
        log = {"warning": str(exc), "file": str(dest), "high_poly": str(high_poly), "bytes": dest.stat().st_size}

    LOG_PATH.write_text(json.dumps(log, indent=2) + "\n", encoding="utf-8")
    print("DONE", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
