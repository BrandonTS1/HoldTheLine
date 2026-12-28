"""Find separate musket geometry on Meshy soldier GLBs and render views."""

from __future__ import annotations

import json
import struct
from collections import defaultdict
from pathlib import Path

import numpy as np
from PIL import Image, ImageDraw

UNIT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units")
OUT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\musket_inspect")
REPORT = OUT_DIR / "report.txt"

UNITS = [
    "continental_regular",
    "british_line_infantry",
    "continental_militiaman",
    "british_camp_follower",
]


def read_glb(path: Path):
    data = path.read_bytes()
    magic, version, length = struct.unpack_from("<4sII", data, 0)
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
    uvs = accessor_array(gltf, blob, prim["attributes"]["TEXCOORD_0"]).astype(np.float32)
    joints = accessor_array(gltf, blob, prim["attributes"]["JOINTS_0"]).astype(np.int32)
    weights = accessor_array(gltf, blob, prim["attributes"]["WEIGHTS_0"]).astype(np.float32)
    indices = accessor_array(gltf, blob, prim["indices"]).reshape(-1).astype(np.int32)
    nodes = gltf["nodes"]
    joint_names = [nodes[j].get("name", f"joint{j}") for j in gltf["skins"][0]["joints"]]
    return pos, uvs, joints, weights, indices, joint_names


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

    for t in range(0, len(indices), 3):
        a, b, c = int(indices[t]), int(indices[t + 1]), int(indices[t + 2])
        union(a, b)
        union(b, c)

    groups = defaultdict(list)
    for i in range(vert_count):
        groups[find(i)].append(i)
    return list(groups.values())


def render_view(pos, indices, axis_x, axis_y, flip_x, path: Path, highlight=None):
    img = Image.new("RGB", (512, 768), (18, 18, 18))
    draw = ImageDraw.Draw(img)
    xs = pos[:, axis_x]
    ys = pos[:, axis_y]
    minx, maxx = float(xs.min()), float(xs.max())
    miny, maxy = float(ys.min()), float(ys.max())
    pad = 0.08
    spanx = max(maxx - minx, 1e-4)
    spany = max(maxy - miny, 1e-4)
    scale = min(480 / spanx, 720 / spany)

    def project(p):
        x = (p[axis_x] - minx) * scale
        y = (p[axis_y] - miny) * scale
        if flip_x:
            x = 480 - x
        px = 16 + x
        py = 752 - y
        return px, py

    highlight_set = set(highlight) if highlight is not None else None
    for t in range(0, len(indices), 3):
        ids = [int(indices[t]), int(indices[t + 1]), int(indices[t + 2])]
        pts = [project(pos[i]) for i in ids]
        color = (210, 210, 210)
        if highlight_set is not None and all(i in highlight_set for i in ids):
            color = (220, 140, 40)
        draw.polygon(pts, outline=color)
    img.save(path)


def main():
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    lines = []
    for name in UNITS:
        pos, uvs, joints, weights, indices, joint_names = load_mesh(name)
        comps = connected_components(indices, len(pos))
        comps.sort(key=len, reverse=True)
        lines.append(f"=== {name} verts={len(pos)} comps={len(comps)} ===")
        for i, comp in enumerate(comps[:12]):
            cpos = pos[comp]
            extent = cpos.max(0) - cpos.min(0)
            lines.append(
                f"  comp[{i}] verts={len(comp)} min={cpos.min(0)} max={cpos.max(0)} extent={extent}"
            )
        # Back-most vertices: smallest Z is likely back or front depending on Meshy.
        z = pos[:, 2]
        back_ids = np.where(z < np.percentile(z, 8))[0]
        front_ids = np.where(z > np.percentile(z, 92))[0]
        lines.append(f"  z_p8={np.percentile(z, 8):.4f} z_p92={np.percentile(z, 92):.4f} back_verts={len(back_ids)} front_verts={len(front_ids)}")
        render_view(pos, indices, 0, 1, False, OUT_DIR / f"{name}_front.png")
        render_view(pos, indices, 2, 1, False, OUT_DIR / f"{name}_side.png")
        render_view(pos, indices, 0, 2, False, OUT_DIR / f"{name}_top.png")
    REPORT.write_text("\n".join(lines), encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
