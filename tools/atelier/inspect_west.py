"""Check the Z11 near mesh in a baked DCC, using its sibling OBJ for object names.

python inspect_west.py [path/to/dcc] [--obj path/to/Z11_near.obj] [--out report.json]
No model modules are imported. All distances are metres and measured on geometry.bin.
"""
import argparse
import csv
import json
from pathlib import Path
import numpy as np
from scipy.spatial import cKDTree

TOL = 0.00025
LIMIT = 4.45
# Full-height back faces of the 120 mm enclosing walls are structure, not furniture.
SHELLS = {
    "Z11 | shared ground hall": (0.944, 4.882),
    "2F | north access and finishes": (5.12, 8.05, 9.223),
    "3F | north access and finishes": (9.52, 13.598),
}
TRAY, LABEL = "Z11 | tray return", "餐具回收"
SERVICES, LOBBY = "Z11 | exposed services", "Z11 | west vestibule"


def read_baked(dcc):
    with (dcc / "parts.csv").open(encoding="utf-8-sig", newline="") as file:
        parts = list(csv.DictReader(file))
    row, = [p for p in parts if (p["group"], p["item"], p["mesh"]) == ("building", "Z11", "near")]
    counts = [int(p["triangles"]) for p in parts]
    start = sum(counts[:parts.index(row)])
    count = int(row["triangles"])
    mesh = dcc / "geometry.bin"
    if mesh.stat().st_size != 72 * sum(counts):
        raise ValueError("DCC parts.csv and geometry.bin sizes disagree")
    raw = np.memmap(mesh, dtype="<f4", mode="r", offset=start*72, shape=(3*count, 6))
    # Runtime east, north, height -> local OBJ east, height, south.
    xyz = raw[:, [0, 2, 1]].astype(float)
    xyz -= [float(row["origin_x"]), 0, float(row["origin_y"])]
    xyz[:, 2] *= -1
    return xyz


def groups(obj):
    for part in obj.read_text(encoding="utf-8-sig").split("\no ")[1:]:
        header, lines = part.split("\n", 1)
        name = header.removeprefix("Z11_near_").replace("_", " ")
        if name.startswith(("Z11 |", "2F |", "3F |", LABEL)):
            data = " ".join(line[2:] for line in lines.splitlines() if line.startswith("v "))
            yield name, np.fromstring(data, sep=" ").reshape(-1, 3)


def inspect(name, points):
    # Survey plan pixels relative to Z11 (1398,1029), 1.55 m/px.
    plan = points[:, [0, 2]]
    s, q = ((plan - np.array([-10.5, 14])*1.55) @
            np.array([[41, 40], [40, -41]]) / np.hypot(41, 40)).T
    z = points[:, 1]
    outer = np.zeros(q.size, dtype=bool)
    if name in SHELLS:
        # Exempt only the back of the miter and the two adjoining wall ends.
        # The floor/ceiling slabs, lights and rear beams still get the full test.
        is_end = np.min(abs(z[:, None] - SHELLS[name]), axis=1) <= TOL
        ends = 4.52 - 0.12*np.array([1., 0.74227568, 0.67009463])
        outer = is_end & (np.min(abs(q[:, None] - ends), axis=1) <= TOL)
    interior = ~outer
    bad = interior & (q < LIMIT-TOL)
    if name.startswith(LOBBY):
        # The vestibule intentionally bridges the gap to the old 3.82 m rear face.
        bad = q < 3.72-TOL
    i = np.argmin(np.where(interior, q, np.inf))
    x, depth = (plan[i] - np.array([20, 2.5])*1.55) @ np.array([[-4, -63], [-63, 4]]) / np.hypot(4, 63)
    return dict(vertices=int(q.size), min_q=round(float(q.min()), 6),
                checked_min_q=round(float(q[i]), 6),
                outer_wall_vertices=int(outer.sum()), below_limit=int(bad.sum()),
                worst_s_q_z_x_depth=np.round([s[i], q[i], z[i], x, depth], 6).tolist())


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("dcc", nargs="?", type=Path, default=Path("dcc"))
    parser.add_argument("--obj", type=Path)
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    dcc = args.dcc.resolve()
    obj = args.obj or dcc.parent/"halls"/"Z11_near.obj"
    xyz = read_baked(dcc)
    tree = cKDTree(xyz)
    results = {}
    failures = []
    for name, vertices in groups(obj):
        if len(vertices) == 0 or name in results:
            raise ValueError(f"Empty or ambiguous object {name}")
        distance, idx = tree.query(vertices)
        if np.max(distance) > TOL:
            raise ValueError(f"OBJ/DCC mismatch for {name}: max vertex distance {distance.max():.6f} m")
        data = results[name] = inspect(name, xyz[idx])
        data["obj_match_max_m"] = round(float(distance.max()), 8)
        if data["below_limit"]:
            failures.append(name)
        if name in SHELLS or name.startswith((TRAY, LABEL, SERVICES, LOBBY)) or data["below_limit"]:
            print(f"{name:36} n={len(idx):6} checked q={data['checked_min_q']:9.5f} "
                  f"outer wall={data['outer_wall_vertices']:3} failed={data['below_limit']:5}")
    missing = [key for key in (*SHELLS, SERVICES, TRAY, LABEL) if not any(n.startswith(key) for n in results)]
    if missing:
        print("Missing required groups:", ", ".join(missing))
    passed = not failures and not missing
    report = dict(passed=passed, dcc=dcc.name, source=obj.name, triangles=len(xyz)//3,
                  limit_m=LIMIT, tolerance_m=TOL, missing=missing, failed=failures, objects=results)
    if args.out:
        args.out.write_text(json.dumps(report, ensure_ascii=False, indent=2)+"\n", encoding="utf-8")
    print("PASS" if passed else "FAIL", f"Z11 near, {len(xyz)//3} triangles, {len(results)} groups")
    return 0 if passed else 1


if __name__ == "__main__":
    raise SystemExit(main())
