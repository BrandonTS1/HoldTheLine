"""Remesh Hold the Line buildings with Meshy so they are usable in the RTS.

Nova's generate_model path leaves multi-million-vertex meshes. This uses the
same Meshy key as Nova and remeshes each finished text-to-3D refine task.
Does not print API keys.
"""

from __future__ import annotations

import json
import sys
import time
import urllib.request
from pathlib import Path

NOVA_CORE = Path(r"C:\LocalAI\core")
sys.path.insert(0, str(NOVA_CORE))

from cloud_media import _download, _http, _json_body, _key, _meshy_create, _meshy_wait  # noqa: E402

PROJECT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line")
BUILDING_DIR = PROJECT_DIR / "SourceArt" / "Buildings"
LOG_PATH = PROJECT_DIR / "SourceArt" / "generation_log.json"
REMESH_URL = "https://api.meshy.ai/openapi/v1/remesh"
LIST_URL = "https://api.meshy.ai/openapi/v2/tasks?type=text-to-3d&page_size=50"

BUILDING_PROMPTS = {
    "continental_headquarters": "American Revolution Continental Army headquarters",
    "british_headquarters": "British Army headquarters from the American Revolution",
    "farm": "American Revolution colonial farm",
    "lumber_camp": "American Revolution lumber camp",
    "powder_mill": "American Revolution powder mill",
    "barracks": "American Revolution wooden barracks",
    "artillery_park": "American Revolution artillery park",
}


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


def match_refine_task(tasks: list[dict], needle: str) -> str:
    needle_l = needle.lower()
    preview_ids = []
    for task in tasks:
        if str(task.get("status") or "") != "SUCCEEDED":
            continue
        payload = task.get("input") if isinstance(task.get("input"), dict) else {}
        prompt = str(payload.get("prompt") or task.get("prompt") or "").lower()
        mode = str(payload.get("mode") or task.get("mode") or "")
        if mode == "preview" and needle_l in prompt:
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


def remesh_one(key: str, name: str, task_id: str) -> Path:
    dest = BUILDING_DIR / f"{name}.glb"
    print(f"[remesh] {name} from task {task_id}...", flush=True)
    remesh_id, status, detail = _meshy_create(
        key,
        {
            "input_task_id": task_id,
            "target_formats": ["glb"],
            "topology": "triangle",
            "target_polycount": 40000,
            "origin_at": "bottom",
        },
        url=REMESH_URL,
    )
    if not remesh_id:
        raise RuntimeError(f"Remesh could not start for {name} ({status}). {detail}".strip())
    done, error = _meshy_wait(key, remesh_id, timeout_sec=600, url=REMESH_URL, label=f"Remesh {name}")
    if done is None:
        raise RuntimeError(error)
    model_url = ((done.get("model_urls") or {}).get("glb")) or ""
    if not model_url:
        raise RuntimeError(f"Remesh finished for {name} with no GLB")
    BUILDING_DIR.mkdir(parents=True, exist_ok=True)
    _download(model_url, dest)
    print(f"[remesh] saved {dest} ({dest.stat().st_size} bytes)", flush=True)
    return dest


def main() -> int:
    key = _key("meshy_api_key")
    if not key:
        print("Meshy key missing in Nova api_keys.json")
        return 1
    tasks = list_tasks(key)
    print(f"[remesh] listed {len(tasks)} text-to-3d tasks", flush=True)
    log = {}
    if LOG_PATH.exists():
        log = json.loads(LOG_PATH.read_text(encoding="utf-8"))
    log.setdefault("remesh", {})
    failed = 0
    for name, needle in BUILDING_PROMPTS.items():
        try:
            task_id = match_refine_task(tasks, needle)
            if not task_id:
                raise RuntimeError(f"No succeeded Meshy task matched {name}")
            dest = remesh_one(key, name, task_id)
            log["remesh"][name] = {"task_id": task_id, "file": str(dest), "bytes": dest.stat().st_size}
        except Exception as exc:
            failed += 1
            log["remesh"][name] = {"error": str(exc)}
            print(f"[remesh] {name} failed: {exc}", flush=True)
        LOG_PATH.write_text(json.dumps(log, indent=2) + "\n", encoding="utf-8")
    print(f"DONE failed={failed}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
