"""Build upright grass clumps that sway in wind."""

from __future__ import annotations

import math
import random
from pathlib import Path

OUT = Path(r"C:\Users\Brandon\Desktop\Hold the Line\SourceArt\Grass")


def add_blade(verts, uvs, faces, origin, yaw, height, width, lean, curve, segments):
    ox, oy = origin
    dx = math.cos(yaw)
    dy = math.sin(yaw)
    px = -dy
    py = dx
    base = len(verts)
    for i in range(segments + 1):
        t = i / float(segments)
        z = height * t
        taper = max(0.12, (1.0 - t) ** 0.68)
        half = width * 0.5 * taper
        bend = curve * (t * t)
        cx = ox + dx * (lean * t + bend)
        cy = oy + dy * (lean * t + bend)
        verts.append((cx + px * half, cy + py * half, z))
        verts.append((cx - px * half, cy - py * half, z))
        uvs.append((0.0, t))
        uvs.append((1.0, t))
    for i in range(segments):
        a = base + i * 2
        b = a + 1
        c = a + 2
        d = a + 3
        faces.append((a, c, b))
        faces.append((b, c, d))


def build_clump(path: Path, seed: int, blade_count: int, radius: float) -> None:
    rng = random.Random(seed)
    verts = []
    uvs = []
    faces = []
    for i in range(blade_count):
        angle = rng.random() * math.tau
        dist = radius * math.sqrt(rng.random())
        origin = (math.cos(angle) * dist, math.sin(angle) * dist)
        yaw = rng.random() * math.tau
        height = 34.0 + rng.random() * 14.0
        width = 1.55 + rng.random() * 0.95
        lean = (rng.random() - 0.5) * 4.5
        curve = 1.6 + rng.random() * 3.4
        add_blade(verts, uvs, faces, origin, yaw, height, width, lean, curve, 3)
        if i % 2 == 0:
            add_blade(
                verts,
                uvs,
                faces,
                origin,
                yaw + math.pi * 0.5,
                height * 0.94,
                width * 0.78,
                lean * 0.4,
                curve * 0.6,
                3,
            )

    lines = ["# Hold the Line grass clump", "o " + path.stem]
    for (x, y, z), (u, v) in zip(verts, uvs):
        lines.append(f"v {x:.4f} {y:.4f} {z:.4f}")
        lines.append(f"vt {u:.4f} {v:.4f}")
    for a, b, c in faces:
        lines.append(f"f {a + 1}/{a + 1} {b + 1}/{b + 1} {c + 1}/{c + 1}")
    path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote {path.name} verts={len(verts)} faces={len(faces)}")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    specs = [
        ("SM_HTL_Grass_A.obj", 11, 14, 8.5),
        ("SM_HTL_Grass_B.obj", 29, 16, 9.5),
        ("SM_HTL_Grass_C.obj", 47, 12, 7.5),
        ("SM_HTL_Grass_D.obj", 73, 15, 9.0),
    ]
    for name, seed, blades, radius in specs:
        build_clump(OUT / name, seed, blades, radius)


if __name__ == "__main__":
    main()
