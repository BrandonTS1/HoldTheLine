"""Probe extra Meshy combat actions. Does not print keys or signed URLs."""

from __future__ import annotations

import sys

sys.path.insert(0, r"C:\LocalAI\core")
from cloud_media import _http, _json_body, _key  # noqa: E402


def dump(items):
    if not isinstance(items, list):
        print("  unexpected payload", flush=True)
        return
    for item in items:
        if isinstance(item, dict):
            print(
                f"  {item.get('action_id')} {item.get('key')} cat={item.get('category')}/{item.get('sub_category')} rig={item.get('rig_type')}",
                flush=True,
            )


def main() -> int:
    key = _key("meshy_api_key")
    if not key:
        print("Meshy key missing")
        return 1
    headers = {"Authorization": f"Bearer {key}"}
    for term in ("fire", "idle", "aiming", "stance", "point"):
        status, raw = _http(
            "GET",
            f"https://api.meshy.ai/openapi/v1/animations/library?search={term}",
            headers,
            timeout=60,
        )
        body = _json_body(raw)
        items = body if isinstance(body, list) else body.get("result") or body.get("data") or []
        print(f"[lib] search={term} status={status}", flush=True)
        dump(items)

    status, raw = _http(
        "GET",
        "https://api.meshy.ai/openapi/v1/animations/library?action_ids=89,95,104,170,222,223,229,232,585",
        headers,
        timeout=60,
    )
    body = _json_body(raw)
    items = body if isinstance(body, list) else body.get("result") or body.get("data") or []
    print(f"[lib] ids status={status}", flush=True)
    dump(items)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
