#!/usr/bin/env python3
"""PetAnything source-workspace commands; Python 3.9+, standard library only."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def catalog():
    return json.loads((ROOT / "catalog/projects.json").read_text(encoding="utf-8"))["projects"]


def select(projects, project_id):
    for project in projects:
        if project["id"] == project_id:
            return project
    raise ValueError("未知项目：" + project_id)


def select_target(projects, args):
    if args.project:
        if args.board or args.backend:
            raise ValueError("工程 ID 与 --board/--backend 二选一")
        return select(projects, args.project)
    if not args.board or not args.backend:
        raise ValueError("请指定工程 ID，或同时指定 --board 和 --backend")
    boards = json.loads((ROOT / "boards/catalog.json").read_text(encoding="utf-8"))["boards"]
    for board in boards:
        if board["id"] == args.board:
            project_id = board["backends"].get(args.backend)
            if not project_id:
                raise ValueError(f"{args.board} 没有 {args.backend} 适配；可选：" + ", ".join(board["backends"]))
            return select(projects, project_id)
    raise ValueError("未知板卡：" + args.board)


def inside_root(relative):
    path = ROOT / relative
    # Imported assets may be symlinks, but must stay inside this workspace.
    path.resolve().relative_to(ROOT)
    return path


def project_environment(project):
    env = os.environ.copy()
    config = ROOT / ".local/toolchains.json"
    if config.exists():
        settings = json.loads(config.read_text(encoding="utf-8")).get(project.get("toolchain"), {})
        # Caller overrides win. Only documented toolchain settings are loaded.
        for key in ("IDF_PATH", "IDF_TOOLS_PATH"):
            if key in settings:
                env.setdefault(key, settings[key])
    return env


def doctor(projects):
    failures = 0
    for project in projects:
        print(f"\n{project['id']} — {project['name']}")
        for relative in [project["path"]] + project.get("required_paths", []):
            path = inside_root(relative)
            ok = path.exists()
            print(f"  {'OK' if ok else 'MISSING'}  {relative}")
            failures += not ok
        for executable in project.get("tools", []):
            found = shutil.which(executable)
            print(f"  {'OK' if found else 'MISSING'}  tool: {executable}")
            failures += not bool(found)
        if project.get("idf_version"):
            idf_path = project_environment(project).get("IDF_PATH")
            available = bool(shutil.which("idf.py")) or bool(idf_path and (Path(idf_path) / "export.sh").is_file())
            print(f"  {'OK' if available else 'MISSING'}  ESP-IDF 环境；要求 {project['idf_version']}")
            failures += not available
        for note in project.get("notes", []):
            print("  NOTE  " + note)
    print(f"\n{failures} 项缺失。doctor 只检查文件和工具可用性；版本、编译及板端状态见集成说明。")
    return 1 if failures else 0


def run_action(project, action, dry_run):
    steps = project.get(action, [])
    if not steps:
        raise ValueError(f"{project['id']} 未定义 {action}；参见 {project['path']}/INTEGRATION.md")
    cwd = inside_root(project["path"])
    print(f"[{project['id']}] cwd={cwd}", flush=True)
    for command in steps:
        print("$ " + shlex.join(command), flush=True)
        if dry_run:
            continue
        result = subprocess.run(command, cwd=cwd, env=project_environment(project), check=False)
        if result.returncode:
            return result.returncode
    return 0


def verify():
    """Check public import paths plus intentional integration changes."""
    changes_file = ROOT / "catalog/integration-changes.json"
    changes = json.loads(changes_file.read_text(encoding="utf-8")) if changes_file.exists() else {"files": {}}
    changed = changes["files"]
    count = failures = local = adapted = 0
    manifests = sorted((ROOT / "provenance").glob("*.json"))
    if not manifests:
        print("FAIL: 没有来源清单")
        return 1
    for manifest in manifests:
        data = json.loads(manifest.read_text(encoding="utf-8"))
        for entry in data["files"]:
            relative = entry["path"]
            if relative.startswith(".local/"):
                local += 1
                continue
            path = inside_root(relative)
            expected = changed.get(relative, {}).get("sha256", entry["sha256"])
            if not path.is_file():
                print("MISSING " + relative)
                failures += 1
                continue
            actual = hashlib.sha256(path.read_bytes()).hexdigest()
            if actual != expected:
                print("CHANGED " + relative)
                failures += 1
            if relative in changed:
                adapted += 1
            count += 1
    for project in catalog():
        for suffix in ["", "/INTEGRATION.md"]:
            if not inside_root(project["path"] + suffix).exists():
                print("MISSING " + project["path"] + suffix)
                failures += 1
    mappings = json.loads((ROOT / "catalog/source-layout.json").read_text(encoding="utf-8"))["mappings"]
    for mapping in mappings:
        path = inside_root(mapping["compatibility_path"])
        target = inside_root(mapping["canonical_path"])
        if not path.is_symlink() or not target.exists() or path.resolve() != target.resolve():
            print("INVALID shared source link: " + mapping["compatibility_path"])
            failures += 1
    print(f"已检查 {len(mappings)} 个共享源码链接。")
    print(f"已检查 {count} 个导入源文件（{adapted} 个已记录集成修改），跳过 {local} 个本地依赖；{failures} 项差异。")
    print("这是导入完整性检查，不是许可证、敏感信息或硬件兼容性认证。")
    return 1 if failures else 0


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    subs = parser.add_subparsers(dest="command", required=True)
    listing = subs.add_parser("list", help="列出已整理工程")
    listing.add_argument("--backend", choices=["frames", "spine", "live2d", "display", "core", "vision"])
    info = subs.add_parser("info", help="显示工程配置")
    info.add_argument("project")
    doc = subs.add_parser("doctor", help="只读检查工具和本地依赖")
    doc.add_argument("project", nargs="?")
    for name in ["build", "test"]:
        command = subs.add_parser(name, help="执行项目的主机构建/测试，不烧录")
        command.add_argument("project", nargs="?")
        command.add_argument("--board")
        command.add_argument("--backend", choices=["frames", "spine", "live2d", "display", "core", "vision"])
        command.add_argument("--dry-run", action="store_true")
    subs.add_parser("verify", help="验证导入来源与已记录集成修改")
    args = parser.parse_args(argv)
    projects = catalog()
    try:
        if args.command == "list":
            for project in projects:
                if args.backend and project["backend"] != args.backend:
                    continue
                print(f"{project['id']:24} {project['backend']:9} {project['path']}")
                print("  " + project["status"])
            return 0
        if args.command == "verify":
            return verify()
        if args.command == "doctor":
            return doctor([select(projects, args.project)] if args.project else projects)
        if args.command == "info":
            project = select(projects, args.project)
            print(json.dumps(project, ensure_ascii=False, indent=2))
            return 0
        return run_action(select_target(projects, args), args.command, args.dry_run)
    except (ValueError, OSError, KeyError) as exc:
        print("ERROR: " + str(exc), file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())
