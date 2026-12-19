# Copyright (c) 2026 bhgv
"""Build a project from the AS3 desktop with a live unsaved dependency.
Собрать проект из рабочего стола AS3 с живой несохранённой зависимостью.
"""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_as3_desktop import ENTRY, LIBRARY, ROOT, paired_exchange


# EN: Build the native SWF, then check an error and successful rebuild in both engines.
# RU: Собрать штатный SWF, проверить ошибку и успешную пересборку в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--new-app", action="store_true", help="create and run an AS3 application from the right shelf")
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-as3-build-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.parent.glob("*.dis"):
            shutil.copyfile(module, assets / module.name)
        shutil.copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        subprocess.run((sys.executable, ROOT / "ide/build_as3_view.py", assets / "desktop-view.swf",
                        "--disvm", args.disvm), check=True, timeout=30)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            (work / "project").mkdir(parents=True)
            project = ENTRY.replace("trace(value);", """trace(value);
            var brush:* = this.graphics;
            if (value == 21) {
                brush.beginFill(0x24b892);
                brush.drawRect(16, 16, 150, 100);
                brush.endFill();
            }""")
            inputs = {} if args.new_app else {
                "Project.as3": project.encode("utf-8"), "project/price.as3": LIBRARY.encode("utf-8")
            }
            for path, data in inputs.items():
                (work / path).write_bytes(data)

            def desktop(connection):
                return (args.disvm, *connection, "--at", "/rpc", "--assets", assets,
                        "--", "--native-spawn", mode,
                        assets / "desktop-paired.dis")

            def player(connection):
                scenario = ("FVM_PAIRED_TEST_NEW_APPLICATION=1",) if args.new_app else ()
                return ("env", "LD_PRELOAD=" + str(args.native_events),
                        *scenario, args.player, *connection, mode, "--window")

            markers = ("PASS right shelf created and ran an unsaved AS3 application",) if args.new_app else (
                "PASS AS3 Compile showed an error in the unsaved dependency",
                "PASS AS3 Build log showed success with the corrected live dependency",
                "PASS AS3 Run used the corrected unsaved dependency")
            paired_exchange(work, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            markers,
                            timeout=30)
            remaining = {str(path.relative_to(work)): path.read_bytes()
                         for path in work.rglob("*") if path.is_file()}
            if remaining != inputs:
                raise RuntimeError(f"{mode}: desktop compilation wrote to the workspace")
            result = "right shelf created and ran an AS3 application" if args.new_app else "AS3 desktop compiled from the live buffers"
            print(f"PASS {mode}: {result}", flush=True)


if __name__ == "__main__":
    main()
