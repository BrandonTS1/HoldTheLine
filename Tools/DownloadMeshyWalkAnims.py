"""Download Meshy walking animations for the Hold the Line units.

Uses Nova's Meshy key loader. Does not print API keys or signed URLs.
"""

from __future__ import annotations

import sys
from pathlib import Path

sys.path.insert(0, r"C:\LocalAI\core")
from cloud_media import _download, _http, _json_body, _key  # noqa: E402

OUT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Anims")

# Rig tasks created with the four Hold the Line characters.
RIGS = {
    "continental_regular": "01a2995a-657e-707e-a1f2-379463835bf6",
    "british_line_infantry": "01a2995b-d951-75e5-adbd-0092dbc5fb40",
    "continental_militiaman": "01a2995d-3258-7091-a4ea-bf426a7dd1aa",
    "british_camp_follower": "01a2995e-d078-7731-8e8c-03c14271a628",
}


def main() -> int:
    key = _key("meshy_api_key")
    if not key:
        print("Meshy key missing")
        return 1
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    failed = 0
    for name, task_id in RIGS.items():
        status, raw = _http(
            "GET",
            f"https://api.meshy.ai/openapi/v1/rigging/{task_id}",
            {"Authorization": f"Bearer {key}"},
            timeout=60,
        )
        body = _json_body(raw)
        result = body.get("result") if isinstance(body.get("result"), dict) else body
        basics = {}
        if isinstance(result, dict):
            basics = result.get("basic_animations") or {}
        if not basics and isinstance(body, dict):
            basics = (body.get("output") or {}).get("basic_animations") or body.get("basic_animations") or {}
        walk_fbx = ""
        walk_glb = ""
        if isinstance(basics, dict):
            walk_fbx = str(basics.get("walking_fbx_url") or "")
            walk_glb = str(basics.get("walking_glb_url") or "")
        print(f"[walk] {name} status={status} has_fbx={bool(walk_fbx)} has_glb={bool(walk_glb)}", flush=True)
        saved = False
        if walk_fbx:
            dest = OUT_DIR / f"{name}_walk.fbx"
            _download(walk_fbx, dest)
            print(f"[walk] saved {dest.name} ({dest.stat().st_size} bytes)", flush=True)
            saved = True
        if walk_glb:
            dest = OUT_DIR / f"{name}_walk.glb"
            _download(walk_glb, dest)
            print(f"[walk] saved {dest.name} ({dest.stat().st_size} bytes)", flush=True)
            saved = True
        if not saved:
            failed += 1
            print(f"[walk] {name} missing walking animation", flush=True)
    print(f"DONE failed={failed}", flush=True)
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
