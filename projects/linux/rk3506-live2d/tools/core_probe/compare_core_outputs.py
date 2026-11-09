#!/usr/bin/env python3
import random
import subprocess
import sys


def run_probe(exe, moc, params):
    cmd = [exe, "--full", moc] + [f"{k}={v}" for k, v in params.items()]
    proc = subprocess.run(cmd, check=True, text=True, stdout=subprocess.PIPE)
    vertices = {}
    drawables = {}
    parameters = []
    in_full = False
    in_params = False
    for line in proc.stdout.splitlines():
        if line == "BEGIN_PARAMS":
            in_params = True
            continue
        if line == "END_PARAMS":
            in_params = False
            continue
        if line == "BEGIN_FULL":
            in_full = True
            continue
        if line == "END_FULL":
            break
        if in_params:
            parts = line.split()
            if parts[0] == "P":
                parameters.append({
                    "index": int(parts[1]),
                    "id": parts[2],
                    "min": float(parts[3]),
                    "max": float(parts[4]),
                    "default": float(parts[5]),
                    "value": float(parts[6]),
                })
            continue
        if not in_full:
            continue
        parts = line.split()
        if parts[0] == "F":
            d = int(parts[2])
            drawables[d] = {
                "render_order": int(parts[4]),
                "opacity": float(parts[6]),
                "vertex_count": int(parts[8]),
            }
        elif parts[0] == "V":
            vertices[(int(parts[1]), int(parts[2]))] = (float(parts[3]), float(parts[4]))
    return drawables, vertices, parameters


def compare_case(name, official, purism, moc, params):
    od, ov, _ = run_probe(official, moc, params)
    pd, pv, _ = run_probe(purism, moc, params)

    max_delta = 0.0
    max_key = None
    for key, a in ov.items():
        b = pv[key]
        delta = max(abs(a[0] - b[0]), abs(a[1] - b[1]))
        if delta > max_delta:
            max_delta = delta
            max_key = key

    hard_mismatches = []
    if set(od) != set(pd):
        hard_mismatches.append("drawable set differs")
    for d in sorted(set(od) & set(pd)):
        for field in ("render_order", "vertex_count"):
            if od[d][field] != pd[d][field]:
                hard_mismatches.append(f"drawable {d} {field}: {od[d][field]} != {pd[d][field]}")
        if abs(od[d]["opacity"] - pd[d]["opacity"]) > 1e-6:
            hard_mismatches.append(f"drawable {d} opacity: {od[d]['opacity']} != {pd[d]['opacity']}")

    print(f"{name}: max_vertex_delta={max_delta:.9g} at {max_key}, hard_mismatches={len(hard_mismatches)}")
    for mismatch in hard_mismatches[:10]:
        print(f"  {mismatch}")


def main():
    if len(sys.argv) != 3:
        print("usage: compare_core_outputs.py official_probe purism_probe", file=sys.stderr)
        return 2

    official, purism = sys.argv[1], sys.argv[2]
    cases = [
        ("ATRI/default", "Samples/Resources/ATRI/ATRI.moc3", {}),
        ("ATRI/head", "Samples/Resources/ATRI/ATRI.moc3", {"ParamAngleX": 25, "ParamAngleY": 10, "ParamMouthOpenY": 1}),
        ("ATRI/extreme", "Samples/Resources/ATRI/ATRI.moc3", {"ParamAngleX": -30, "ParamAngleY": 30, "ParamAngleZ": -30, "ParamEyeLOpen": 0, "ParamEyeROpen": 0}),
        ("lian/default", "Samples/Resources/lian/lian0.moc3", {}),
        ("lian/head", "Samples/Resources/lian/lian0.moc3", {"ParamAngleX": 25, "ParamAngleY": 10, "ParamMouthOpenY": 1}),
        ("lian/extreme", "Samples/Resources/lian/lian0.moc3", {"ParamAngleX": -30, "ParamAngleY": 30, "ParamAngleZ": -30, "ParamEyeLOpen": 0, "ParamEyeROpen": 0}),
    ]

    for name, moc, params in cases:
        compare_case(name, official, purism, moc, params)

    rng = random.Random(12345)
    for model_name, moc in [
        ("ATRI", "Samples/Resources/ATRI/ATRI.moc3"),
        ("lian", "Samples/Resources/lian/lian0.moc3"),
    ]:
        _, _, parameters = run_probe(official, moc, {})
        worst = (0.0, None, None)
        for case_index in range(50):
            params = {}
            for parameter in parameters:
                lo = parameter["min"]
                hi = parameter["max"]
                if hi > lo:
                    params[parameter["id"]] = rng.uniform(lo, hi)
            od, ov, _ = run_probe(official, moc, params)
            pd, pv, _ = run_probe(purism, moc, params)
            max_delta = 0.0
            max_key = None
            for key, a in ov.items():
                b = pv[key]
                delta = max(abs(a[0] - b[0]), abs(a[1] - b[1]))
                if delta > max_delta:
                    max_delta = delta
                    max_key = key
            if max_delta > worst[0]:
                worst = (max_delta, case_index, max_key)
        print(f"{model_name}/random50: worst_max_vertex_delta={worst[0]:.9g} case={worst[1]} at {worst[2]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
