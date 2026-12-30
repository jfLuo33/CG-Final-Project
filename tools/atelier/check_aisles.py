"""Check dining hall routes against the near meshes from Campus --model.

python tools/atelier/check_aisles.py dcc routes.json --out clearance.json
routes.json is a list of {"id":"M11","name":"...","path":[[x,D,Z],...]}.
Use metres in the SW (M11) or east (Z11) facade frame. x runs to the
right, D is positive inside and Z is the absolute height at the feet.

Each straight segment sweeps a rectangular section, with vertical height
relative to its interpolated grade. This checks mesh obstructions only.
Floor support, walking physics and objects outside the specified building
are separate checks. Requires Python and NumPy, no Blender installation.
"""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import sys

import numpy as np


FRAMES = {"M11": 10, "Z11": 3}
OFFSETS = (-.28, 0., .28)
HEIGHTS = (.46, 1.15, 1.72)
SAMPLE = np.dtype([("xyz", "<f4", 3), ("uv", "<f4", 2), ("rgb", "u1", 3), ("mat", "u1")])


def rows(path):
    with path.open(encoding="utf-8-sig", newline="") as stream:
        return list(csv.DictReader(stream))


def mesh(folder, hall):
    offset = 0
    for row in rows(folder / "parts.csv"):
        count = int(row["triangles"])
        if row["group"] == "building" and row["item"] == hall and row["mesh"] == "near":
            break
        offset += count
    else:
        raise ValueError(f"Missing near mesh for {hall}")
    raw = np.memmap(folder / "geometry.bin", SAMPLE, mode="r",
                    offset=offset * 3 * SAMPLE.itemsize, shape=(count, 3))
    tri = raw["xyz"].astype(float)
    if not count or not np.isfinite(tri).all():
        raise ValueError(f"Bad vertex stream for {hall}")
    outline = rows(Path(__file__).resolve().parents[2] / "data" / "halls.csv")
    points = np.array([(float(r["map_x"]), float(r["map_y"])) for r in outline if r["id"] == hall])
    i = FRAMES[hall]
    a, b = points[i], points[(i + 1) % len(points)]
    u = (a - b) / np.linalg.norm(a - b)
    origin = ((a + b) / 2 - [1360., 979.]) * 1.55
    tri[:, :, 1] *= -1  # DCC north -> map south
    tri[:, :, :2] = (tri[:, :, :2] - origin) @ np.array([u, (u[1], -u[0])]).T
    return raw, tri, tri.min(axis=1), tri.max(axis=1)


def clip(poly, axis, boundary, sign):
    """Clip a convex polygon by one half-space, retaining coplanar faces."""
    if not poly:
        return []
    result = []
    a = poly[-1]
    for b in poly:
        inside = (a[axis] - boundary) * sign >= 0
        keep = (b[axis] - boundary) * sign >= 0
        if inside != keep:
            result.append(a + (b - a) * ((boundary - a[axis]) / (b[axis] - a[axis])))
        if keep:
            result.append(b)
        a = b
    return result


def segment(model, a, b):
    raw, tri, lo, hi = model
    delta = b - a
    length = np.linalg.norm(delta[:2])
    if length < 1e-6:
        raise ValueError(f"Segment with no horizontal extent at {a}")
    tangent = delta[:2] / length
    side = np.array([-tangent[1], tangent[0], 0.])
    extent = abs(side) * OFFSETS[-1]
    low = np.minimum(a, b) - extent + [0., 0., HEIGHTS[0]]
    high = np.maximum(a, b) + extent + [0., 0., HEIGHTS[-1]]
    ids = np.flatnonzero(((lo <= high) & (hi >= low)).all(axis=1))
    # Shear the segment's grade out of Z, turning the swept volume into a box.
    local = tri[ids] - a
    dist = local[:, :, :2] @ tangent
    local[:, :, 2] -= dist * (delta[2] / length)
    local[:, :, 1] = local @ side
    local[:, :, 0] = dist
    limits = [(0., length), (OFFSETS[0], OFFSETS[-1]), (HEIGHTS[0], HEIGHTS[-1])]
    lines = set()
    hits = []
    for index, face in zip(ids, local):
        poly = list(face)
        for axis, (lower, upper) in enumerate(limits):
            poly = clip(clip(poly, axis, lower, 1), axis, upper, -1)
            if not poly:
                break
        if not poly:
            continue
        s, lateral, h = min(poly, key=lambda p: p[0])
        point = a + delta * (s / length) + side * lateral + [0., 0., h]
        hits.append((s, int(index), point))
        # Report nine reproducible sight lines as well as thin obstacles
        # between those lines. The whole prism determines the pass/fail result.
        for x in OFFSETS:
            cut = clip(clip(poly, 1, x, 1), 1, x, -1)
            for z in HEIGHTS:
                if cut and min(p[2] for p in cut) <= z <= max(p[2] for p in cut):
                    lines.add((x, z))
    contacts = []
    for s, index, point in sorted(hits):
        if contacts and s - contacts[-1]["distance_m"] < .10:
            continue
        vertex = raw[index, 0]
        contacts.append(dict(distance_m=round(float(s), 4), x_D_Z_m=point.round(4).tolist(),
                             triangle=index, rgb=vertex["rgb"].tobytes().hex(), material=int(vertex["mat"])))
        if len(contacts) == 12:
            break
    return dict(length_m=round(float(length), 4), intersecting_triangles=len(hits),
                blocked_offset_height_m=sorted(lines), contacts=contacts)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dcc", type=Path)
    parser.add_argument("routes", help="JSON file or - to read stdin")
    parser.add_argument("--out", type=Path, help="Evidence JSON, default stdout")
    args = parser.parse_args()
    data = sys.stdin.read() if args.routes == "-" else Path(args.routes).read_text(encoding="utf-8-sig")
    routes = json.loads(data)
    if not isinstance(routes, list) or not routes:
        parser.error("Expected a non-empty list of routes")
    models = {}
    report = dict(method="continuous segment prisms", offsets_m=OFFSETS, heights_m=HEIGHTS,
                  meshes={}, routes=[], passed=True)
    for route in routes:
        hall, name = route["id"], route["name"]
        path = np.asarray(route["path"], dtype=float)
        if hall not in FRAMES or path.ndim != 2 or path.shape[1] != 3 or len(path) < 2 or not np.isfinite(path).all():
            parser.error(f"Invalid coordinates or hall in {name}")
        if hall not in models:
            models[hall] = mesh(args.dcc, hall)
            raw = models[hall][0]
            report["meshes"][hall] = dict(frame=FRAMES[hall], triangles=len(raw),
                                          sha256=hashlib.sha256(raw).hexdigest())
        steps = [segment(models[hall], a, b) for a, b in zip(path, path[1:])]
        blocked = [k for k, step in enumerate(steps) if step["intersecting_triangles"]]
        report["routes"].append(dict(id=hall, name=name, path=path.tolist(), segments=steps, passed=not blocked))
        report["passed"] &= not blocked
        print(hall, name, "BLOCKED" if blocked else "PASS", len(steps), "segments", file=sys.stderr)
        for k in blocked:
            for hit in steps[k]["contacts"]:
                print(" segment", k + 1, "x,D,Z", hit["x_D_Z_m"], "color", hit["rgb"], file=sys.stderr)
    payload = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.out:
        args.out.write_text(payload, encoding="utf-8")
    else:
        sys.stdout.write(payload)
    return 0 if report["passed"] else 1


if __name__ == "__main__":
    sys.exit(main())
