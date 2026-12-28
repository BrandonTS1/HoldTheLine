"""Split the field gun GLB into a body mesh and two wheel meshes."""

from __future__ import annotations

import json
import struct
from pathlib import Path

import numpy as np

SRC = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units\field_gun.glb")
OUT_DIR = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Units")
WHEEL_Z = 0.28


def read_glb(path: Path):
    data = path.read_bytes()
    length = struct.unpack_from("<I", data, 8)[0]
    off = 12
    chunks = []
    while off < length:
        clen, ctype = struct.unpack_from("<I4s", data, off)
        off += 8
        chunks.append((ctype, data[off : off + clen]))
        off += clen
    return json.loads(chunks[0][1].decode("utf-8")), chunks[1][1]


def accessor_array(js, blob, idx):
    acc = js["accessors"][idx]
    bv = js["bufferViews"][acc["bufferView"]]
    start = bv.get("byteOffset", 0) + acc.get("byteOffset", 0)
    count = acc["count"]
    ncomp = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}[acc["type"]]
    dtype = {5121: np.uint8, 5123: np.uint16, 5125: np.uint32, 5126: np.float32}[acc["componentType"]]
    arr = np.frombuffer(blob, dtype=dtype, count=count * ncomp, offset=start)
    return arr.reshape(count, ncomp).copy() if ncomp > 1 else arr.copy()


def pad4(data: bytes) -> bytes:
    pad = (4 - (len(data) % 4)) % 4
    return data + (b"\x00" * pad)


def write_obj(path: Path, part: dict) -> None:
    verts = part["POSITION"]
    normals = part["NORMAL"]
    uvs = part["TEXCOORD_0"]
    indices = part["indices"].reshape(-1, 3)
    lines = ["# Hold the Line field gun part in Unreal centimeters", "o {}".format(path.stem)]
    for vert in verts:
        # glTF Y-up meters to Unreal Z-up centimeters.
        lines.append("v {:.4f} {:.4f} {:.4f}".format(float(vert[0]) * 100.0, float(vert[2]) * 100.0, float(vert[1]) * 100.0))
    for uv in uvs:
        lines.append("vt {:.6f} {:.6f}".format(float(uv[0]), float(uv[1])))
    for normal in normals:
        lines.append("vn {:.6f} {:.6f} {:.6f}".format(float(normal[0]), float(normal[2]), float(normal[1])))
    for tri in indices:
        a, b, c = (int(tri[0]) + 1, int(tri[1]) + 1, int(tri[2]) + 1)
        # Y/Z swap is a reflection, so reverse winding.
        lines.append("f {0}/{0}/{0} {2}/{2}/{2} {1}/{1}/{1}".format(a, b, c))
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")


def write_glb(path: Path, js: dict, blob: bytes) -> None:
    json_bytes = pad4(json.dumps(js, separators=(",", ":")).encode("utf-8"))
    bin_bytes = pad4(blob)
    total = 12 + 8 + len(json_bytes) + 8 + len(bin_bytes)
    out = bytearray()
    out += struct.pack("<4sII", b"glTF", 2, total)
    out += struct.pack("<I4s", len(json_bytes), b"JSON")
    out += json_bytes
    out += struct.pack("<I4s", len(bin_bytes), b"BIN\x00")
    out += bin_bytes
    path.write_bytes(out)


def extract_part(verts, normals, tangents, uvs, indices, mask, recenter=False):
    tris = indices[mask]
    used = np.unique(tris)
    remap = {int(old): i for i, old in enumerate(used)}
    new_idx = np.vectorize(remap.get)(tris).astype(np.uint32).reshape(-1)
    new_verts = verts[used].copy()
    center = np.zeros(3, dtype=np.float32)
    if recenter and len(new_verts):
        center = (new_verts.min(0) + new_verts.max(0)) * 0.5
        new_verts -= center
    return {
        "POSITION": new_verts.astype(np.float32),
        "NORMAL": normals[used].astype(np.float32),
        "TANGENT": tangents[used].astype(np.float32),
        "TEXCOORD_0": uvs[used].astype(np.float32),
        "indices": new_idx,
        "center": center.astype(np.float32),
    }


def build_glb(src_js, src_blob, part) -> tuple[dict, bytes]:
    buffers = []
    views = []
    accessors = []
    blob = bytearray()

    def add_view(data: bytes, target=None):
        offset = len(blob)
        blob.extend(data)
        while len(blob) % 4:
            blob.append(0)
        view = {"buffer": 0, "byteOffset": offset, "byteLength": len(data)}
        if target is not None:
            view["target"] = target
        views.append(view)
        return len(views) - 1

    def add_accessor(arr, type_name, component, target=None, minmax=False):
        raw = np.ascontiguousarray(arr).tobytes()
        view = add_view(raw, target)
        acc = {
            "bufferView": view,
            "componentType": component,
            "count": int(arr.shape[0] if arr.ndim > 1 else arr.shape[0]),
            "type": type_name,
        }
        if minmax:
            acc["min"] = arr.min(0).tolist()
            acc["max"] = arr.max(0).tolist()
        accessors.append(acc)
        return len(accessors) - 1

    pos = add_accessor(part["POSITION"], "VEC3", 5126, 34962, True)
    nrm = add_accessor(part["NORMAL"], "VEC3", 5126, 34962)
    tan = add_accessor(part["TANGENT"], "VEC4", 5126, 34962)
    uv = add_accessor(part["TEXCOORD_0"], "VEC2", 5126, 34962)
    ind = add_accessor(part["indices"], "SCALAR", 5125, 34963)

    # Copy original images.
    images = []
    for image in src_js.get("images", []):
        bv = src_js["bufferViews"][image["bufferView"]]
        start = bv.get("byteOffset", 0)
        img = src_blob[start : start + bv["byteLength"]]
        images.append({"bufferView": add_view(img), "mimeType": image.get("mimeType", "image/png")})

    js = {
        "asset": {"version": "2.0", "generator": "HoldTheLine field gun split"},
        "buffers": [{"byteLength": len(blob)}],
        "bufferViews": views,
        "accessors": accessors,
        "images": images,
        "textures": src_js.get("textures", []),
        "materials": src_js.get("materials", []),
        "meshes": [
            {
                "primitives": [
                    {
                        "attributes": {
                            "POSITION": pos,
                            "NORMAL": nrm,
                            "TANGENT": tan,
                            "TEXCOORD_0": uv,
                        },
                        "indices": ind,
                        "material": 0,
                    }
                ]
            }
        ],
        "nodes": [{"mesh": 0}],
        "scenes": [{"nodes": [0]}],
        "scene": 0,
    }
    return js, bytes(blob)


def main() -> int:
    js, blob = read_glb(SRC)
    prim = js["meshes"][0]["primitives"][0]
    verts = accessor_array(js, blob, prim["attributes"]["POSITION"])
    normals = accessor_array(js, blob, prim["attributes"]["NORMAL"])
    tangents = accessor_array(js, blob, prim["attributes"]["TANGENT"])
    uvs = accessor_array(js, blob, prim["attributes"]["TEXCOORD_0"])
    indices = accessor_array(js, blob, prim["indices"]).reshape(-1, 3)

    left = np.all(verts[indices][:, :, 2] >= WHEEL_Z, axis=1)
    right = np.all(verts[indices][:, :, 2] <= -WHEEL_Z, axis=1)
    body = ~(left | right)

    parts = {
        "field_gun_body.glb": extract_part(verts, normals, tangents, uvs, indices, body, False),
        "field_gun_wheel_l.glb": extract_part(verts, normals, tangents, uvs, indices, left, True),
        "field_gun_wheel_r.glb": extract_part(verts, normals, tangents, uvs, indices, right, True),
    }
    centers = {}
    for name, part in parts.items():
        out_js, out_blob = build_glb(js, blob, part)
        dest = OUT_DIR / name
        write_glb(dest, out_js, out_blob)
        write_obj(dest.with_suffix(".obj"), part)
        centers[name] = part["center"].tolist()
        print(f"wrote {dest} verts={len(part['POSITION'])} tris={len(part['indices'])//3} center={part['center']}")

    (OUT_DIR / "field_gun_split.json").write_text(json.dumps(centers, indent=2) + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
