# Copyright (c) 2027 bhgv
"""Check the editor and model viewer with live DisVM directory ownership.
Проверить редактор и просмотрщик с настоящей службой каталогов DisVM.
"""
import argparse
import re
import struct
import subprocess
import zlib
import os
import sys
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory

from check_as3_desktop_open import ROOT, paired_exchange


# EN: Encode one checked PNG chunk from its type and bytes.
# RU: Упаковать секцию PNG с контрольной суммой из типа и байтов.
def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))


# EN: Build a red and green two-pixel image without stored binary fixtures.
# RU: Собрать два пикселя PNG, красный и зелёный, без двоичных файлов в Git.
def two_pixels():
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">II5B", 2, 1, 8, 2, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(b"\0\xff\0\0\0\xff\0")) + chunk(b"IEND", b""))


# EN: A 14 by 14 grid exceeds the legacy 384 triangles and icon budget.
# RU: Сетка 14 на 14 превышает прежние 384 треугольника и бюджет значка.
def stl_grid():
    lines = ["solid grid"]
    for x in range(14):
        for y in range(14):
            corners = [(x, y), (x+1, y), (x+1, y+1), (x, y+1)]
            for triangle in ((0, 1, 2), (0, 2, 3)):
                lines.extend(("facet normal 0 0 1", "outer loop"))
                lines.extend("vertex %d %d 0" % corners[i] for i in triangle)
                lines.extend(("endloop", "endfacet"))
    return "\n".join(lines + ["endsolid grid", ""])


# EN: Check 8.sh with a local pair, the AS3 default and actual model draws.
# RU: Проверить 8.sh с локальной парой, AS3 по умолчанию и отрисовкой модели.
def launch(args, workspace, mode, assets, kind):
    env = dict(os.environ, DISVM_EXECUTABLE=str(args.disvm), FLASHVM_STYX_PLAYER=str(args.player),
               FVM_TEST_MODEL_PICKER=kind, FVM_IDE_CRASH_DIR=str(assets.parent / "reports"),
               XDG_RUNTIME_DIR=str(assets.parent))
    if args.ascii_stl:
        env["FVM_TEST_ASCII_STL"] = "1"
    if args.camera_burst:
        env["FVM_TEST_CAMERA_BURST"] = "1"
    command = [ROOT / "8.sh", "--out", assets.parent]
    probe = subprocess.check_output([*command, "--list-renderers"], env=env, text=True)
    if not probe.startswith(("auto=cpu gles3=", "auto=gles3 gles3=hardware")):
        raise RuntimeError(f"Unexpected renderer probe {probe}")
    use_gl = args.direct or (mode == "--jit" and "gles3=unavailable" not in probe)
    backend = "gles3-software" if use_gl else "cpu"
    if args.auto_renderer:
        use_gl = probe.startswith("auto=gles3 ")
        backend = "auto"
        print(probe.strip(), flush=True)
        if args.require_hardware and not use_gl:
            raise RuntimeError("The installed player did not detect a hardware GLES3 device")
    result = subprocess.run([*command, mode, "--local-pair", "--renderer", backend], env=env, cwd=workspace,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, timeout=120)
    count = re.search(r"FlashVM mesh hardware=([01]) gles_draws=(\d+) cpu_draws=(\d+)", result.stdout)
    if (result.returncode or not count or f"PASS shared {kind} file dialog" not in result.stdout or
            int(count[2 if use_gl else 3]) == 0 or
            (not use_gl and int(count[2]) != 0) or
            (use_gl and (count[1] == "1") != ("gles3=hardware" in probe))):
        raise RuntimeError(f"Unexpected {backend} results\n{probe}{result.stdout}")
    print(count[0], flush=True)
    direct = re.search(r"FlashVM direct model hardware=([01]) frames=(\d+)", result.stdout)
    if args.auto_renderer and not use_gl and (direct or count[1] != "0"):
        raise RuntimeError(f"Automatic CPU fallback reported a GPU path\n{result.stdout}")
    if args.direct or (args.auto_renderer and use_gl):
        if not direct or int(direct[2]) < 3 or direct[1] != count[1] or int(count[3]):
            raise RuntimeError(f"Missing direct model frames on open, zoom and orbit\n{result.stdout}")
        print(direct[0], flush=True)
    if args.camera_burst:
        if ("PASS camera zoom and orbit bursts" not in result.stdout or
                (not direct and int(count[2])+int(count[3]) != 5)):
            raise RuntimeError("Expected three initial draws and one per camera burst")


# EN: Run the installed production SWF and an SDL player linked with the event probe.
# RU: Запустить штатный SWF и плеер SDL с тестовым источником событий.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "movie", "font"):
        parser.add_argument("--" + name, type=lambda s: Path(s).resolve(), required=True)
    parser.add_argument("--glb", action="store_true", help="Also test the ModelIO-enabled player")
    parser.add_argument("--stl", action="store_true", help="Check binary STL through the shared viewer")
    parser.add_argument("--ply", action="store_true", help="Check binary PLY via the shared viewer")
    parser.add_argument("--images", action="store_true", help="Also test an image-codec player")
    parser.add_argument("--launcher", action="store_true", help="Run GLB, PLY and binary STL through 8.sh and check draw counters")
    parser.add_argument("--camera-burst", action="store_true", help="Check batched PLY camera redraws via 8.sh")
    parser.add_argument("--ascii-stl", action="store_true", help="Check a 392-facet ASCII STL through the IDE")
    renderer = parser.add_mutually_exclusive_group()
    renderer.add_argument("--direct", action="store_true", help="Require EGL textures, including a software GL driver")
    renderer.add_argument("--auto-renderer", action="store_true", help="Verify automatic hardware or CPU selection")
    renderer.add_argument("--require-hardware", action="store_true", help="Require actual hardware direct frames on auto")
    args = parser.parse_args()
    args.auto_renderer = args.auto_renderer or args.require_hardware
    if args.direct or args.auto_renderer:
        args.camera_burst = True
    if args.direct or (args.auto_renderer and not (os.environ.get("DISPLAY") or os.environ.get("WAYLAND_DISPLAY"))):
        os.environ.setdefault("SDL_VIDEODRIVER", "offscreen")
        os.environ.setdefault("EGL_PLATFORM", "surfaceless")
    if args.ascii_stl and args.camera_burst:
        parser.error("Choose one dedicated camera or STL scenario")
    if args.ascii_stl or args.camera_burst:
        args.launcher = True
    if args.launcher:
        args.glb = True
        args.stl = True
        args.ply = True
    cases = (["image"] if args.images else []) + (["glb"] if args.glb else [])
    cases += (["stl"] if args.stl else []) + (["ply"] if args.ply else []) + ["model", "editor"]
    if args.ascii_stl:
        cases = ["stl"]
    if args.camera_burst:
        cases = ["ply"]
    if not args.auto_renderer:
        os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-dialog-") as directory:
        root = Path(directory)
        assets = root / "desktop-ide-as3"
        (assets / "fonts").mkdir(parents=True)
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copyfile(args.movie, assets / "desktop-view.swf")
        shutil.copyfile(args.font, assets / "fonts/default.ttf")
        if args.launcher:
            shutil.copyfile(ROOT / "disVM/runtime/run-desktop-ide.sh", assets / "run-desktop-ide.sh")
        for mode in ("--jit", "--no-jit"):
            for kind in cases:
                workspace = root / (kind + mode)
                workspace.mkdir()
                source = workspace / "probe-Я.as3"
                source.write_text('trace("Открыт");\n', encoding="utf-8")
                (workspace / "second.as3").write_text('trace("Second");\n', encoding="utf-8")
                if kind == "image":
                    (workspace / "first.png").write_bytes(two_pixels())
                elif kind != "editor":
                    (workspace / ".flashvm-as3-language").write_text("1")
                    for folder in ("Авиация", "Архив", "Детали", "Персонажи", "Сцены"):
                        (workspace / folder).mkdir()
                    for name in ("beacon.obj", "boat.obj", "brilliant.stl", "woman.smd"):
                        shutil.copyfile(ROOT / "ide/as3/models" / Path(name).stem / name, workspace / name)
                    for name in ("Лодка.obj", "Маяк.obj", "Парус.obj"):
                        shutil.copyfile(workspace / "boat.obj", workspace / name)

                    if kind == "glb":
                        (workspace / "boat.obj").unlink()
                        (workspace / "brilliant.stl").unlink()
                        subprocess.run([sys.executable, ROOT / "ide/build_glb_example.py",
                                        workspace / "planet.GLB"], check=True)

                    if kind == "stl":
                        (workspace / "boat.obj").unlink()
                        # EN/RU: Exact binary shape overrides solid / Размер важнее префикса solid.
                        header = b"solid example".ljust(80, b"\0") + struct.pack("<I", 2)
                        first = struct.pack("<12fH", 0, 0, 1, -1, -1, 0, 1, -1, 0, 1, 1, 0, 0)
                        last = struct.pack("<12fH", 0, 0, 1, -1, -1, 0, 1, 1, 0, -1, 1, 0, 0)
                        if args.ascii_stl:
                            (workspace / "boat.STL").write_text(stl_grid(), encoding="ascii")
                        else:
                            (workspace / "boat.STL").write_bytes(header + first + last)

                    if kind == "ply":
                        (workspace / "boat.obj").unlink()
                        # EN/RU: One red big-endian quad / Красный четырёхугольник big-endian.
                        header = (b"ply\nformat binary_big_endian 1.0\nelement vertex 4\n"
                                  b"property float x\nproperty float y\nproperty float z\n"
                                  b"element face 1\nproperty list uchar int vertex_indices\n"
                                  b"property uchar red\nproperty uchar green\nproperty uchar blue\nend_header\n")
                        vertices = struct.pack(">12f", -1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0)
                        face = struct.pack(">B4i3B", 4, 0, 1, 2, 3, 255, 0, 0)
                        (workspace / "boat.PLY").write_bytes(header + vertices + face)

                if args.launcher and kind in ("glb", "stl", "ply"):
                    launch(args, workspace, mode, assets, kind)
                    print("PASS", mode, "8.sh", kind, flush=True)
                    continue

                def player(connection):
                    prefix = ("env", "FVM_TEST_MODEL_PICKER=" + kind) if kind != "editor" else ()
                    if kind == "image":
                        prefix = ("env", "FVM_TEST_IMAGE_PICKER=1")
                    return (*prefix, args.player, *connection, mode, "--window")

                def desktop(connection):
                    return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--",
                            "--native-spawn", mode, assets / "desktop-paired.dis")

                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS shared " + kind + " file dialog",), timeout=100)
                if kind == "editor" and source.read_bytes() != (workspace / "копия.as3").read_bytes():
                    raise RuntimeError("Save As bytes changed")
                print("PASS", mode, kind, flush=True)


if __name__ == "__main__":
    main()
