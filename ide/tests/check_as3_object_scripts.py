# Copyright (c) 2026 bhgv
"""Exercise native object script editing in the paired AS3 desktop.
Проверить редактирование скриптов объектов в парном рабочем столе AS3.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, paired_exchange
from paired_as3_svg_scenes import NESTED


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    words = [source.encode().hex() for source in ('trace(101);', 'trace("AS2 Привет");', 'trace("AS3 Привет");')]
    before = b"trace(100);".hex()
    original = NESTED.replace("L|HolderArt|", f"S|1|{before}\nL|HolderArt|").replace(
        "E|3\n", f"E|3\nU|3|1|{before}\nU|3|3|{before}\n")
    expected = original.replace(f"S|1|{before}", f"S|1|{words[1]}").replace(
        f"U|3|1|{before}", f"U|3|1|{words[0]}").replace(f"U|3|3|{before}", f"U|3|3|{words[2]}")
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-object-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        for mode in ("--no-jit", "--jit"):
            build = ("--no-jit",) if mode == "--no-jit" else ()
            subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                            "--disvm", args.disvm, *build), check=True, timeout=30)
            source = original
            records = ("U|3|1|", "S|1|", "U|3|3|")
            for profile, (record, word) in enumerate(zip(records, words)):
                work = root / f"{mode[2:]}-as{profile + 1}"
                work.mkdir()
                (work / "Scene.svg").write_text(source, encoding="utf-8")

                def desktop(connection):
                    return (args.disvm, *connection, "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
                            "--", "--native-spawn", mode, assets / "desktop-paired.dis")

                def player(connection):
                    return ("env", "LD_PRELOAD=" + str(args.native_events), f"FVM_OBJECT_PROFILE={profile}",
                            args.player, *connection, mode, "--window")

                paired_exchange(work, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS AS3 applied the selected script through native menus",), timeout=20)
                revised = source.replace(record + before, record + word)
                actual = (work / "Saved.svg").read_text(encoding="utf-8")
                if actual != revised or (work / "Scene.svg").read_bytes() != source.encode():
                    raise RuntimeError(f"{mode}: AS{profile + 1} changed other records:\n{actual}")
                source = actual
            if source != expected:
                raise RuntimeError(f"{mode}: final SVG differs from the three expected edits")
            print(f"PASS {mode}: independent AS1, AS2 and AS3 source bytes and unchanged SVG cover", flush=True)


if __name__ == "__main__":
    main()
