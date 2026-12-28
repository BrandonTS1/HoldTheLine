"""Inspect Meshy soldier GLBs for skeleton joints and baked musket geometry."""

from __future__ import annotations

import json
import struct
from pathlib import Path

import numpy as np
from PIL import Image

UNIT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units")
OUT = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\musket_mesh_inspect.txt")

UNITS = [
    "continental_regular",
    "british_line_infantry",
    "continental_militiaman",
    "british_camp_follower",
]


def read_glb(path: Path):
    data = path.read_bytes()
    magic, version, length = struct.unpack_from("<4sII", data, 0)
    if magic != b"glTF":
        raise RuntimeError(f"{path} is not a GLB")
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


COMPONENT = {
    5120: ("b", 1),
    5121: ("B", 1),
    5122: ("h", 2),
    5123: ("H", 2),
    5125: ("I", 4),
    5126: ("f", 4),
}
TYPE_COUNT = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4, "MAT4": 16}


def accessor_array(gltf, blob, index):
    acc = gltf["accessors"][index]
    view = gltf["bufferViews"][acc["bufferView"]]
    fmt, size = COMPONENT[acc["componentType"]]
    ncomp = TYPE_COUNT[acc["type"]]
    count = acc["count"]
    stride = view.get("byteStride", size * ncomp)
    start = view.get("byteOffset", 0) + acc.get("byteOffset", 0)
    out = np.zeros((count, ncomp), dtype=np.float32 if fmt == "f" else np.int32)
    for i in range(count):
        vals = struct.unpack_from("<" + fmt * ncomp, blob, start + i * stride)
        out[i] = vals
    return out


def sample_color(image: Image.Image, uv):
    w, h = image.size
    u = float(uv[0]) % 1.0
    v = float(uv[1]) % 1.0
    x = min(w - 1, max(0, int(u * (w - 1))))
    y = min(h - 1, max(0, int((1.0 - v) * (h - 1))))
    return image.getpixel((x, y))[:3]


def inspect_unit(name: str, lines: list[str]):
    glb_path = UNIT_DIR / f"{name}.glb"
    tex_path = UNIT_DIR / "Anims" / f"{name}_draw_shoot.fbm" / "Material_0_baseColor.jpg"
    gltf, blob = read_glb(glb_path)
    lines.append(f"=== {name} ===")
    nodes = gltf.get("nodes", [])
    skins = gltf.get("skins", [])
    lines.append(f"nodes={len(nodes)} meshes={len(gltf.get('meshes', []))} skins={len(skins)}")
    if skins:
        joints = skins[0].get("joints", [])
        joint_names = [nodes[j].get("name", f"joint{j}") for j in joints]
        lines.append("joints: " + ", ".join(joint_names))
    mesh = gltf["meshes"][0]
    prim = mesh["primitives"][0]
    pos = accessor_array(gltf, blob, prim["attributes"]["POSITION"])
    uvs = accessor_array(gltf, blob, prim["attributes"]["TEXCOORD_0"]) if "TEXCOORD_0" in prim["attributes"] else None
    joints = accessor_array(gltf, blob, prim["attributes"]["JOINTS_0"]) if "JOINTS_0" in prim["attributes"] else None
    weights = accessor_array(gltf, blob, prim["attributes"]["WEIGHTS_0"]) if "WEIGHTS_0" in prim["attributes"] else None
    indices = accessor_array(gltf, blob, prim["indices"]).reshape(-1).astype(np.int32)
    lines.append(f"verts={len(pos)} tris={len(indices)//3} bounds_min={pos.min(0)} bounds_max={pos.max(0)}")

    image = Image.open(tex_path).convert("RGB") if tex_path.exists() else None
    if joints is not None and skins:
        joint_names = [nodes[j].get("name", f"joint{j}") for j in skins[0]["joints"]]
        dominant = joints[np.arange(len(joints)), np.argmax(weights, axis=1)]
        counts = {}
        for j in dominant:
            counts[int(j)] = counts.get(int(j), 0) + 1
        top = sorted(counts.items(), key=lambda kv: kv[1], reverse=True)[:12]
        lines.append("dominant bones: " + ", ".join(f"{joint_names[j]}:{c}" for j, c in top))

    if image is None or uvs is None:
        return

    # Wood-like musket colors: brown, not skin, not uniform.
    musket_tris = []
    for t in range(0, len(indices), 3):
        ids = indices[t : t + 3]
        uv = uvs[ids].mean(0)
        r, g, b = sample_color(image, uv)
        brown = r > 55 and r < 170 and g > 30 and g < 120 and b < 80 and r > g + 8 and g > b - 5
        metal = r < 90 and g < 90 and b < 90 and abs(int(r) - int(g)) < 18 and abs(int(g) - int(b)) < 18 and (r + g + b) > 40
        if brown or metal:
            musket_tris.append(ids)

    if not musket_tris:
        lines.append("no brown/metal triangles found")
        return

    musket_ids = np.unique(np.concatenate(musket_tris))
    musket_pos = pos[musket_ids]
    lines.append(
        f"candidate musket verts={len(musket_ids)} tris={len(musket_tris)} "
        f"bounds_min={musket_pos.min(0)} bounds_max={musket_pos.max(0)}"
    )
    if joints is not None and skins:
        joint_names = [nodes[j].get("name", f"joint{j}") for j in skins[0]["joints"]]
        dominant = joints[musket_ids][np.arange(len(musket_ids)), np.argmax(weights[musket_ids], axis=1)]
        counts = {}
        for j in dominant:
            counts[int(j)] = counts.get(int(j), 0) + 1
        top = sorted(counts.items(), key=lambda kv: kv[1], reverse=True)
        lines.append("musket dominant bones: " + ", ".join(f"{joint_names[j]}:{c}" for j, c in top))


def main():
    lines = []
    for name in UNITS:
        try:
            inspect_unit(name, lines)
        except Exception as exc:
            lines.append(f"=== {name} ERROR {exc} ===")
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print("\n".join(lines))


if __name__ == "__main__":
    main()
