import json
import struct
from pathlib import Path

SRC = Path(r"C:\Users\Brandon\Desktop\Hold the Line\customassets\Village.glb")
OUT = Path(r"C:\Users\Brandon\Desktop\Hold the Line\Saved\Screenshots")
OUT.mkdir(parents=True, exist_ok=True)

data = SRC.read_bytes()
json_len = struct.unpack_from("<I", data, 12)[0]
js = json.loads(data[20:20 + json_len])
off = 12 + 8 + json_len
bin_len = struct.unpack_from("<I", data, off)[0]
blob = data[off + 8:off + 8 + bin_len]

for i, img in enumerate(js["images"]):
    bv = js["bufferViews"][img["bufferView"]]
    start = bv.get("byteOffset", 0)
    chunk = blob[start:start + bv["byteLength"]]
    ext = "jpg" if "jpeg" in img["mimeType"] else "png"
    dest = OUT / f"Village_tex_{i}.{ext}"
    dest.write_bytes(chunk)
    print(dest.name, len(chunk), img["mimeType"], img.get("name"))
