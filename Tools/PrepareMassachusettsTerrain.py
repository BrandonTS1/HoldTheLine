"""Download CC0 Poly Haven ground textures and bake Massachusetts terrain maps."""

from __future__ import annotations

import json
import math
import urllib.request
from pathlib import Path

import numpy as np
from PIL import Image

PROJECT = Path(r"C:\Users\Brandon\Desktop\Hold the Line")
OUT = PROJECT / "SourceArt" / "Terrain"
TEX = OUT / "Textures"
HALF = 16000.0
ALBEDO_RES = 4096
HEIGHT_RES = 257

TEXTURES = {
    "grass_ground": ["diff", "nor_gl", "rough"],
    "brown_mud": ["diff", "nor_gl", "rough"],
    "forest_ground_04": ["diff", "nor_gl", "rough"],
    "dry_mud_field_001": ["diff", "nor_gl", "rough"],
    "rock_wall_02": ["diff", "nor_gl", "rough"],
}


HEADERS = {"User-Agent": "HoldTheLineTerrain/1.0 (local game asset fetch)"}


def download(url: str, dest: Path) -> None:
    dest.parent.mkdir(parents=True, exist_ok=True)
    if dest.exists() and dest.stat().st_size > 1024:
        print(f"have {dest.name}")
        return
    print(f"get {url}")
    req = urllib.request.Request(url, headers=HEADERS)
    with urllib.request.urlopen(req) as resp, open(dest, "wb") as out:
        out.write(resp.read())


def fetch_textures() -> None:
    TEX.mkdir(parents=True, exist_ok=True)
    for asset, maps in TEXTURES.items():
        req = urllib.request.Request(f"https://api.polyhaven.com/files/{asset}", headers=HEADERS)
        with urllib.request.urlopen(req) as resp:
            files = json.loads(resp.read().decode("utf-8"))
        key_for = {"diff": "Diffuse", "nor_gl": "nor_gl", "rough": "Rough"}
        for suffix in maps:
            info = files[key_for[suffix]]["2k"]["jpg"]
            download(info["url"], TEX / f"{asset}_{suffix}_2k.jpg")


def fade(t: np.ndarray) -> np.ndarray:
    return t * t * (3.0 - 2.0 * t)


TOWNS = [
    (-9200.0, 1800.0, 980.0, 22.0),
    (-1800.0, 9200.0, 980.0, 22.0),
    (8600.0, -2200.0, 980.0, 22.0),
    (1800.0, -9000.0, 980.0, 22.0),
    (-7800.0, -8800.0, 980.0, 22.0),
    (9000.0, 8200.0, 980.0, 22.0),
    (-3200.0, 4200.0, 860.0, 22.0),
    (3800.0, -3600.0, 860.0, 22.0),
    (0.0, 0.0, 1100.0, 20.0),
]


def road_distance(x: np.ndarray, y: np.ndarray) -> np.ndarray:
    return np.abs(x - y) / 1.41421356


def cross_distance(x: np.ndarray, y: np.ndarray) -> np.ndarray:
    return np.abs(x + y) / 1.41421356


def height_at(x: np.ndarray, y: np.ndarray) -> np.ndarray:
    h = np.zeros_like(x, dtype=np.float32)
    h += 110.0 * np.sin(x * 0.00019) * np.cos(y * 0.00016)
    h += 70.0 * np.sin(x * 0.00011 + y * 0.00014 + 0.8)
    h += 40.0 * np.sin(x * 0.00041 + 1.3) * np.sin(y * 0.00037 + 0.4)
    h += 22.0 * np.sin((x - y) * 0.00053)

    road = road_distance(x, y)
    t = fade(np.clip(1.0 - road / 520.0, 0.0, 1.0)) * 0.72
    h = h * (1.0 - t) + 18.0 * t
    cross = cross_distance(x, y)
    c = fade(np.clip(1.0 - cross / 380.0, 0.0, 1.0)) * 0.55
    h = h * (1.0 - c) + 18.0 * c

    pads = [(-5000.0, -5000.0, 1600.0, 24.0), (5000.0, 5000.0, 1600.0, 24.0)]
    pads.extend(TOWNS)
    for cx, cy, radius, target in pads:
        d = np.hypot(x - cx, y - cy)
        p = np.clip(1.0 - d / radius, 0.0, 1.0)
        p = fade(p)
        h = h * (1.0 - p) + target * p
    return h.astype(np.float32)


def load_rgb(path: Path) -> np.ndarray:
    return np.asarray(Image.open(path).convert("RGB"), dtype=np.float32) / 255.0


def sample_tiled(tex: np.ndarray, u: np.ndarray, v: np.ndarray) -> np.ndarray:
    h, w = tex.shape[:2]
    x = np.mod(u, 1.0) * (w - 1)
    y = np.mod(v, 1.0) * (h - 1)
    x0 = np.floor(x).astype(np.int32)
    y0 = np.floor(y).astype(np.int32)
    x1 = np.minimum(x0 + 1, w - 1)
    y1 = np.minimum(y0 + 1, h - 1)
    sx = (x - x0)[..., None]
    sy = (y - y0)[..., None]
    c00 = tex[y0, x0]
    c10 = tex[y0, x1]
    c01 = tex[y1, x0]
    c11 = tex[y1, x1]
    return (c00 * (1 - sx) + c10 * sx) * (1 - sy) + (c01 * (1 - sx) + c11 * sx) * sy


def field_mask(x: np.ndarray, y: np.ndarray) -> np.ndarray:
    mask = np.zeros_like(x, dtype=np.float32)
    fields = [
        (-8200, -1800, -4200, 1800),
        (-1800, 4200, 1800, 8200),
        (4200, -8200, 8200, -4200),
        (-9000, 3500, -5200, 7800),
        (5200, -7800, 9000, -3500),
        (-2500, -9000, 1600, -5200),
        (2500, 5200, 7800, 9000),
        (-12800, -4200, -9800, -800),
        (9800, 800, 12800, 4200),
        (-4200, 9800, -800, 12800),
        (800, -12800, 4200, -9800),
        (-12800, 6200, -9800, 10800),
        (9800, -10800, 12800, -6200),
        (-6200, -12800, -1800, -9800),
        (1800, 9800, 6200, 12800),
        (-1500, -2500, 1500, 2500),
    ]
    for x0, y0, x1, y1 in fields:
        inside = (x > x0) & (x < x1) & (y > y0) & (y < y1)
        edge = np.minimum(np.minimum(x - x0, x1 - x), np.minimum(y - y0, y1 - y))
        local = np.clip(edge / 280.0, 0.0, 1.0)
        mask = np.maximum(mask, np.where(inside, local, 0.0))
    return mask


def woods_mask(x: np.ndarray, y: np.ndarray, road: np.ndarray) -> np.ndarray:
    edge = np.clip((np.maximum(np.abs(x), np.abs(y)) - 10800.0) / 2600.0, 0.0, 1.0)
    woodlots = np.clip(1.0 - np.hypot(x + 2500.0, y - 6200.0) / 2200.0, 0.0, 1.0)
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x - 2800.0, y + 6400.0) / 2200.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x + 11000.0, y - 2000.0) / 2400.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x - 11000.0, y + 1800.0) / 2400.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x + 2000.0, y + 11500.0) / 2300.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x - 1600.0, y - 11200.0) / 2300.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x + 6400.0, y - 6400.0) / 1800.0, 0.0, 1.0))
    woodlots = np.maximum(woodlots, np.clip(1.0 - np.hypot(x - 6400.0, y + 6400.0) / 1800.0, 0.0, 1.0))
    return np.clip(np.maximum(edge, woodlots), 0.0, 1.0)


def bake() -> None:
    grass = load_rgb(TEX / "grass_ground_diff_2k.jpg")
    mud = load_rgb(TEX / "brown_mud_diff_2k.jpg")
    forest = load_rgb(TEX / "forest_ground_04_diff_2k.jpg")
    field = load_rgb(TEX / "dry_mud_field_001_diff_2k.jpg")
    grass_n = load_rgb(TEX / "grass_ground_nor_gl_2k.jpg")
    mud_n = load_rgb(TEX / "brown_mud_nor_gl_2k.jpg")
    forest_n = load_rgb(TEX / "forest_ground_04_nor_gl_2k.jpg")
    field_n = load_rgb(TEX / "dry_mud_field_001_nor_gl_2k.jpg")

    xs = np.linspace(-HALF, HALF, ALBEDO_RES, dtype=np.float32)
    ys = np.linspace(-HALF, HALF, ALBEDO_RES, dtype=np.float32)
    x, y = np.meshgrid(xs, ys)
    h = height_at(x, y)
    road = road_distance(x, y)
    cross = cross_distance(x, y)
    road_m = fade(np.clip(1.0 - road / 280.0, 0.0, 1.0))
    shoulder = fade(np.clip(1.0 - np.abs(road - 340.0) / 180.0, 0.0, 1.0)) * 0.4
    cross_m = fade(np.clip(1.0 - cross / 220.0, 0.0, 1.0)) * 0.85
    fields = field_mask(x, y)
    woods = woods_mask(x, y, road)
    towns = np.zeros_like(x, dtype=np.float32)
    for cx, cy, radius, _target in TOWNS:
        towns = np.maximum(towns, fade(np.clip(1.0 - np.hypot(x - cx, y - cy) / (radius * 0.72), 0.0, 1.0)))

    tile = 1800.0
    u = (x + HALF) / tile
    v = (y + HALF) / tile
    g = sample_tiled(grass, u, v)
    m = sample_tiled(mud, u * 1.15, v * 1.15)
    f = sample_tiled(forest, u * 0.9, v * 0.9)
    d = sample_tiled(field, u * 0.75, v * 0.75)
    gn = sample_tiled(grass_n, u, v)
    mn = sample_tiled(mud_n, u * 1.15, v * 1.15)
    fn = sample_tiled(forest_n, u * 0.9, v * 0.9)
    dn = sample_tiled(field_n, u * 0.75, v * 0.75)

    g = np.clip(g * np.array([0.62, 0.86, 0.40], dtype=np.float32), 0.0, 1.0)
    m = np.clip(m * np.array([0.94, 0.82, 0.62], dtype=np.float32), 0.0, 1.0)
    albedo = g.copy()
    normal = gn.copy()
    ww = woods[..., None]
    albedo = albedo * (1 - ww) + f * ww
    normal = normal * (1 - ww) + fn * ww
    tw = towns[..., None] * 0.55
    albedo = albedo * (1 - tw) + m * tw
    normal = normal * (1 - tw) + mn * tw
    rw = np.clip(road_m + shoulder + cross_m, 0.0, 1.0)[..., None]
    albedo = albedo * (1 - rw) + m * rw
    normal = normal * (1 - rw) + mn * rw

    shade = np.clip(0.96 + (h - h.min()) / max(1.0, float(h.max() - h.min())) * 0.16, 0.90, 1.12)
    albedo = np.clip(albedo * shade[..., None], 0.0, 1.0)

    Image.fromarray((albedo * 255).astype(np.uint8), "RGB").save(OUT / "T_MassachusettsAlbedo.png")
    Image.fromarray((np.clip(normal, 0, 1) * 255).astype(np.uint8), "RGB").save(OUT / "T_MassachusettsNormal.png")

    hx = np.linspace(-HALF, HALF, HEIGHT_RES, dtype=np.float32)
    hy = np.linspace(-HALF, HALF, HEIGHT_RES, dtype=np.float32)
    gx, gy = np.meshgrid(hx, hy)
    gh = height_at(gx, gy)
    np.save(OUT / "massachusetts_height.npy", gh)
    preview = (gh - gh.min()) / max(1.0, float(gh.max() - gh.min()))
    Image.fromarray((preview * 255).astype(np.uint8), "L").save(OUT / "massachusetts_height_preview.png")
    Image.fromarray((albedo * 255).astype(np.uint8), "RGB").resize((1024, 1024)).save(OUT / "massachusetts_albedo_preview.png")
    print(f"baked height min={gh.min():.1f} max={gh.max():.1f}")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    fetch_textures()
    bake()
    print("Massachusetts terrain maps ready")


if __name__ == "__main__":
    main()
