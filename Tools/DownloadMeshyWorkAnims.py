"""Download Meshy idle and worker animations for Hold the Line.

Uses Nova's Meshy key loader. Does not print API keys or signed URLs.
"""

from __future__ import annotations

import sys
import time
from pathlib import Path

sys.path.insert(0, r"C:\LocalAI\core")
from cloud_media import _download, _http, _json_body, _key  # noqa: E402

OUT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Anims")
ANIM_URL = "https://api.meshy.ai/openapi/v1/animations"

RIGS = {
    "continental_regular": "01a2995a-657e-707e-a1f2-379463835bf6",
    "british_line_infantry": "01a2995b-d951-75e5-adbd-0092dbc5fb40",
    "continental_militiaman": "01a2995d-3258-7091-a4ea-bf426a7dd1aa",
    "british_camp_follower": "01a2995e-d078-7731-8e8c-03c14271a628",
}

IDLE = {"idle": 0}
WORKER_ACTIONS = {
    "farm": 283,
    "chop": 237,
    "carry": 551,
    "collect": 284,
}


def wait_task(key: str, task_id: str, timeout_sec: int = 300) -> dict:
    headers = {"Authorization": f"Bearer {key}"}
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


def download_action(key: str, headers: dict, unit_name: str, rig_id: str, action_name: str, action_id: int) -> bool:
    dest = OUT_DIR / f"{unit_name}_{action_name}.fbx"
    if dest.exists() and dest.stat().st_size > 1000:
        print(f"[anim] already have {dest.name}", flush=True)
        return True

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
        print(f"[anim] {unit_name} {action_name} create failed", flush=True)
        return False

    try:
        done = wait_task(key, task_id)
    except Exception as exc:
        print(f"[anim] {unit_name} {action_name} {exc}", flush=True)
        return False

    result = done.get("result") if isinstance(done.get("result"), dict) else {}
    fbx_url = str(result.get("animation_fbx_url") or "")
    if not fbx_url:
        print(f"[anim] {unit_name} {action_name} missing fbx", flush=True)
        return False
    _download(fbx_url, dest)
    print(f"[anim] saved {dest.name} ({dest.stat().st_size} bytes)", flush=True)
    return True


def main() -> int:
    key = _key("meshy_api_key")
    if not key:
        print("Meshy key missing")
        return 1

    OUT_DIR.mkdir(parents=True, exist_ok=True)
    headers = {"Authorization": f"Bearer {key}", "Content-Type": "application/json"}
    failed = 0

    for unit_name, rig_id in RIGS.items():
        for action_name, action_id in IDLE.items():
            if not download_action(key, headers, unit_name, rig_id, action_name, action_id):
                failed += 1
        if unit_name in {"continental_militiaman", "british_camp_follower"}:
            for action_name, action_id in WORKER_ACTIONS.items():
                if not download_action(key, headers, unit_name, rig_id, action_name, action_id):
                    failed += 1

    print(f"DONE failed={failed}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
