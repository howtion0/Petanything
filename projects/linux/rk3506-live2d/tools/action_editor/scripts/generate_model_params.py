#!/usr/bin/env python3
import argparse
import json
import re
import subprocess
from pathlib import Path


def collect_cdi_names(path):
    names = {}
    data = json.loads(path.read_text(encoding="utf-8"))

    def walk(node):
        if isinstance(node, list):
            for item in node:
                walk(item)
        elif isinstance(node, dict):
            if isinstance(node.get("Id"), str) and isinstance(node.get("Name"), str):
                names[node["Id"]] = node["Name"]
            for value in node.values():
                walk(value)

    walk(data)
    return names


def group_for(param_id):
    if "Mouth" in param_id:
        return "嘴巴"
    if "Eye" in param_id or "Brow" in param_id or "Cheek" in param_id:
        return "面部"
    if "Body" in param_id or param_id == "ParamBreath":
        return "身体"
    if "hand" in param_id.lower() or param_id in {"Param12", "Param13"}:
        return "手部"
    if "hair" in param_id.lower():
        return "头发"
    if "dress" in param_id.lower():
        return "服装"
    return "模型"


def read_core_params(core_probe, moc):
    output = subprocess.check_output([str(core_probe), "--full", str(moc)], text=True)
    params = []
    in_params = False
    for line in output.splitlines():
        if line == "BEGIN_PARAMS":
            in_params = True
            continue
        if line == "END_PARAMS":
            break
        if not in_params:
            continue
        match = re.match(r"^P\s+\d+\s+(\S+)\s+([-+.\deE]+)\s+([-+.\deE]+)\s+([-+.\deE]+)\s+([-+.\deE]+)$", line)
        if not match:
            continue
        param_id, min_v, max_v, def_v, _ = match.groups()
        params.append({
            "id": param_id,
            "min": float(min_v),
            "max": float(max_v),
            "def": float(def_v),
        })
    return params


def main():
    parser = argparse.ArgumentParser(description="Generate action editor model parameter config.")
    parser.add_argument("--model", default="ATRI")
    parser.add_argument("--render-model", default="ATRI_lvgl_1024")
    parser.add_argument("--moc", default="assets/resources/ATRI_lvgl_1024/ATRI.moc3")
    parser.add_argument("--cdi", default="assets/resources/ATRI_lvgl_1024/ATRI.cdi3.json")
    parser.add_argument("--core-probe", default="build/linux-x86_64/opengl_sdl/tools/core_probe/openlive2d_core_probe")
    parser.add_argument("--out", default="tools/action_editor/models/atri/params.js")
    args = parser.parse_args()

    names = collect_cdi_names(Path(args.cdi))
    params = read_core_params(Path(args.core_probe), Path(args.moc))
    for param in params:
        param["name"] = names.get(param["id"], param["id"])
        param["group"] = group_for(param["id"])

    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    payload = {
        "model": args.model,
        "renderModel": args.render_model,
        "params": params,
    }
    out.write_text(
        "window.OPENLIVE2D_MODEL_CONFIG = "
        + json.dumps(payload, ensure_ascii=False, indent=2)
        + ";\n",
        encoding="utf-8",
    )
    print(f"wrote {out} ({len(params)} params)")


if __name__ == "__main__":
    main()
