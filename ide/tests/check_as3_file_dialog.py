# Copyright (c) 2027 bhgv
"""Check the editor and model viewer with live DisVM directory ownership.
Проверить редактор и просмотрщик с настоящей службой каталогов DisVM.
"""
import argparse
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


# EN: Run the installed production SWF and an SDL player linked with the event probe.
# RU: Запустить штатный SWF и плеер SDL с тестовым источником событий.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "movie", "font"):
        parser.add_argument("--" + name, type=lambda s: Path(s).resolve(), required=True)
    parser.add_argument("--glb", action="store_true", help="Also test the ModelIO-enabled player")
    parser.add_argument("--images", action="store_true", help="Also test an image-codec player")
    args = parser.parse_args()
    cases = (["image"] if args.images else []) + (["glb"] if args.glb else []) + ["model", "editor"]
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-dialog-") as directory:
        root = Path(directory)
        assets = root / "assets"
        (assets / "fonts").mkdir(parents=True)
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copyfile(args.movie, assets / "desktop-view.swf")
        shutil.copyfile(args.font, assets / "fonts/default.ttf")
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
                        shutil.copyfile(ROOT / "ide/as3/models" / name, workspace / name)
                    for name in ("Лодка.obj", "Маяк.obj", "Парус.obj"):
                        shutil.copyfile(workspace / "boat.obj", workspace / name)

                    if kind == "glb":
                        (workspace / "boat.obj").unlink()
                        (workspace / "brilliant.stl").unlink()
                        subprocess.run([sys.executable, ROOT / "ide/build_glb_example.py",
                                        workspace / "planet.GLB"], check=True)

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
