"""Extract baked musket geometry from Meshy line-infantry GLBs."""

from __future__ import annotations

import json
import struct
from collections import defaultdict
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

UNIT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units")
OUT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\Muskets")
REPORT = OUT_DIR / "extract_report.txt"

UNITS = {
    "continental_regular": "ContinentalRegular",
    "british_line_infantry": "BritishLineInfantry",
}


def read_glb(path: Path):
    data = path.read_bytes()
    length = struct.unpack_from("<I", data, 8)[0]
    offset = 12
    json_chunk = None
    bin_chunk = None
    while offset < length:
        chunk_len, chunk_type = struct.unpack_from("<I4s", data, offset)
        offset += 8
        chunk = data[offset : offset + chunk_len]
        offset += chunk_len
        if chunk_type == b"JSON":
            json_chunk = json.loads(chunk.decode("utf-8"))
        elif chunk_type == b"BIN\x00":
            bin_chunk = chunk
    return json_chunk, bin_chunk


COMPONENT = {5120: ("b", 1), 5121: ("B", 1), 5122: ("h", 2), 5123: ("H", 2), 5125: ("I", 4), 5126: ("f", 4)}
TYPE_COUNT = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def accessor_array(gltf, blob, index):
    acc = gltf["accessors"][index]
    view = gltf["bufferViews"][acc["bufferView"]]
    fmt, size = COMPONENT[acc["componentType"]]
    ncomp = TYPE_COUNT[acc["type"]]
    count = acc["count"]
    stride = view.get("byteStride", size * ncomp)
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    dtype = np.float32 if fmt == "f" else np.int32
    out = np.zeros((count, ncomp), dtype=dtype)
    unpack = struct.Struct("<" + fmt * ncomp).unpack_from
    for i in range(count):
        out[i] = unpack(blob, start + i * stride)
    return out


def load_mesh(name: str):
    gltf, blob = read_glb(UNIT_DIR / f"{name}.glb")
    prim = gltf["meshes"][0]["primitives"][0]
    pos = accessor_array(gltf, blob, prim["attributes"]["POSITION"]).astype(np.float32)
    nrm = accessor_array(gltf, blob, prim["attributes"]["NORMAL"]).astype(np.float32) if "NORMAL" in prim["attributes"] else None
    uvs = accessor_array(gltf, blob, prim["attributes"]["TEXCOORD_0"]).astype(np.float32)
    indices = accessor_array(gltf, blob, prim["indices"]).reshape(-1).astype(np.int32)
    return pos, nrm, uvs, indices


def connected_components(indices: np.ndarray, vert_count: int):
    parent = np.arange(vert_count, dtype=np.int32)

    def find(x):
        while parent[x] != x:
            parent[x] = parent[parent[x]]
            x = parent[x]
        return x

    def union(a, b):
        ra, rb = find(a), find(b)
        if ra != rb:
            parent[rb] = ra

    tris = indices.reshape(-1, 3)
    for a, b, c in tris:
        union(int(a), int(b))
        union(int(b), int(c))

    groups = defaultdict(list)
    for i in range(vert_count):
        groups[find(i)].append(i)
    return [np.array(v, dtype=np.int32) for v in groups.values()]


def is_musket_component(pos: np.ndarray, comp: np.ndarray) -> bool:
    cpos = pos[comp]
    mn, mx = cpos.min(0), cpos.max(0)
    extent = mx - mn
    centroid = cpos.mean(0)
    longest = float(extent.max())
    shortest = float(extent.min())
    behind = centroid[2] < -0.04
    tall = extent[1] > 0.28
    thin = shortest < 0.09
    long = longest > 0.34
    high_enough = mx[1] > 0.85
    return behind and thin and long and tall and high_enough


def select_musket_components(pos: np.ndarray, comps, seed_comps):
    if not seed_comps:
        return []
    seed_pts = pos[np.unique(np.concatenate(seed_comps))]
    center = seed_pts.mean(0)
    _, _, vh = np.linalg.svd(seed_pts - center, full_matrices=False)
    axis = vh[0]
    selected = []
    for comp in comps:
        cpos = pos[comp]
        centroid = cpos.mean(0)
        extent = cpos.max(0) - cpos.min(0)
        if centroid[2] > -0.05:
            continue
        if float(extent.min()) > 0.085:
            continue
        rel = centroid - center
        dist = float(np.linalg.norm(rel - axis * np.dot(rel, axis)))
        # Keep pieces on the musket shaft, plus the thin sling beside it.
        if dist <= 0.075 or (dist <= 0.13 and float(extent.min()) < 0.04 and extent[1] > 0.18):
            selected.append(comp)
    return selected


def write_obj(path: Path, pos, nrm, uvs, indices, keep_tris):
    used = sorted({int(i) for tri in keep_tris for i in tri})
    remap = {old: new + 1 for new, old in enumerate(used)}
    with path.open("w", encoding="utf-8") as handle:
        handle.write("# extracted musket\n")
        for old in used:
            p = pos[old]
            # Convert Meshy Y-up meters into Unreal Z-up centimeters.
            # Unreal OBJ import flips Y, so negate depth to keep the musket on the back.
            handle.write(f"v {p[0] * 100.0:.6f} {-p[2] * 100.0:.6f} {p[1] * 100.0:.6f}\n")
        for old in used:
            uv = uvs[old]
            handle.write(f"vt {uv[0]:.6f} {uv[1]:.6f}\n")
        if nrm is not None:
            for old in used:
                n = nrm[old]
                handle.write(f"vn {n[0]:.6f} {-n[2]:.6f} {n[1]:.6f}\n")
        for tri in keep_tris:
            a, b, c = (remap[int(tri[0])], remap[int(tri[1])], remap[int(tri[2])])
            if nrm is not None:
                handle.write(f"f {a}/{a}/{a} {b}/{b}/{b} {c}/{c}/{c}\n")
            else:
                handle.write(f"f {a}/{a} {b}/{b} {c}/{c}\n")
    return used


def raster_mask(uvs, tris, size, path: Path):
    img = Image.new("L", (size, size), 0)
    draw = ImageDraw.Draw(img)
    for tri in tris:
        pts = []
        for idx in tri:
            u, v = uvs[int(idx)]
            pts.append((u * (size - 1), (1.0 - v) * (size - 1)))
        draw.polygon(pts, fill=255)
    img = img.filter(ImageFilter.MaxFilter(5))
    img.save(path)
    return img


def uv_overlap(body_uvs, body_tris, musket_mask: Image.Image) -> float:
    mask = np.array(musket_mask)
    h, w = mask.shape
    hits = 0
    total = 0
    for tri in body_tris[::3]:
        uv = body_uvs[tri].mean(0)
        x = int(np.clip(uv[0], 0, 1) * (w - 1))
        y = int(np.clip(1.0 - uv[1], 0, 1) * (h - 1))
        total += 1
        if mask[y, x] > 0:
            hits += 1
    return hits / max(total, 1)


def render_highlight(pos, indices, musket_ids, path: Path):
    img = Image.new("RGB", (512, 768), (18, 18, 18))
    draw = ImageDraw.Draw(img)
    xs, ys = pos[:, 0], pos[:, 1]
    minx, maxx = float(xs.min()), float(xs.max())
    miny, maxy = float(ys.min()), float(ys.max())
    scale = min(480 / max(maxx - minx, 1e-4), 720 / max(maxy - miny, 1e-4))
    musket_set = set(int(i) for i in musket_ids)

    def project(p):
        return 16 + (p[0] - minx) * scale, 752 - (p[1] - miny) * scale

    for t in range(0, len(indices), 3):
        ids = [int(indices[t]), int(indices[t + 1]), int(indices[t + 2])]
        pts = [project(pos[i]) for i in ids]
        color = (230, 150, 40) if all(i in musket_set for i in ids) else (90, 90, 90)
        draw.polygon(pts, outline=color)
    img.save(path)


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    lines = []
    for src_name, dest_name in UNITS.items():
        pos, nrm, uvs, indices = load_mesh(src_name)
        comps = connected_components(indices, len(pos))
        seed_comps = [c for c in comps if is_musket_component(pos, c)]
        musket_comps = select_musket_components(pos, comps, seed_comps)
        musket_ids = np.unique(np.concatenate(musket_comps)) if musket_comps else np.array([], dtype=np.int32)
        musket_set = set(int(i) for i in musket_ids)
        musket_tris = []
        body_tris = []
        for t in range(0, len(indices), 3):
            tri = indices[t : t + 3]
            if all(int(i) in musket_set for i in tri):
                musket_tris.append(tri)
            else:
                body_tris.append(tri)
        lines.append(f"=== {src_name} comps={len(comps)} seed={len(seed_comps)} musket_comps={len(musket_comps)} musket_verts={len(musket_ids)} musket_tris={len(musket_tris)} ===")
        for i, comp in enumerate(sorted(musket_comps, key=len, reverse=True)):
            cpos = pos[comp]
            lines.append(f"  musket_comp[{i}] verts={len(comp)} min={cpos.min(0)} max={cpos.max(0)} extent={cpos.max(0)-cpos.min(0)}")
        obj_path = OUT_DIR / f"SM_{dest_name}_Musket.obj"
        write_obj(obj_path, pos, nrm, uvs, indices, musket_tris)
        mask = raster_mask(uvs, musket_tris, 1024, OUT_DIR / f"T_{dest_name}_MusketMask.png")
        overlap = uv_overlap(uvs, np.array(body_tris), mask)
        lines.append(f"  body_uv_overlap={overlap:.4f} obj={obj_path.name}")
        render_highlight(pos, indices, musket_ids, OUT_DIR / f"{src_name}_musket_highlight.png")
        tex_src = UNIT_DIR / "Anims" / f"{src_name}_draw_shoot.fbm" / "Material_0_baseColor.jpg"
        if tex_src.exists():
            Image.open(tex_src).save(OUT_DIR / f"T_{dest_name}_Musket_BaseColor.jpg")
    REPORT.write_text("\n".join(lines), encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
