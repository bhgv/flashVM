# Copyright (c) 2026 bhgv
"""Verify pending nested artwork and AS2 drafts at the IDE close prompt.
Проверить черновики графики и AS2 вложенного клипа при закрытии IDE.
"""

import argparse
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_as3_brush_undo import replace_once
from check_as3_nested_brush import SCRIPT, check_saved, replay
from paired_as3_svg_scenes import NESTED


CHANGED_SCRIPT = 'trace("CLOSE DRAFT");'  # Edited AS2 fixture / Изменённый исходник AS2.


# EN: Build a test-only view whose single released stroke waits for the SDL probe.
# RU: Собрать отдельное представление, где расчёт единственного мазка ждёт сигнала SDL.
def close_assets(out, work):
    ide = Path(__file__).resolve().parents[1]
    fixture = work / "fixture"
    fixture.mkdir()
    for name in ("build_as3_view.py", "build_tutorials.py"):
        shutil.copyfile(ide / name, fixture / name)
    for name in ("as2", "assets"):
        (fixture / name).symlink_to(ide / name, target_is_directory=True)
    sources = fixture / "as3"
    shutil.copytree(ide / "as3", sources)
    fit = "            var path:String = BrushOutline.outline(samples, diameter, square, released);"
    replace_once(sources / "BrushOutline.as3", (
        ("geometry:*, mode:Number):String {", "geometry:*, mode:Number, closeGate:*):String {"),
        (fit, "            closeGate.recv();\n" + fit),
    ))
    replace_once(sources / "BrushFitQueue.as3", (
        ("package desktop {\n", "package desktop {\n    import flashvm.Channel;\n"),
        ("            job.cut = false;\n            job.task = BrushOutline.fit",
         '            job.cut = false;\n            job.closeGate = new Channel("local", 1);\n'
         "            job.task = BrushOutline.fit"),
        ("surface.protection(), surface.mode);", "surface.protection(), surface.mode, job.closeGate);"),
    ))
    dirty = "        public function dirtyInk():Boolean {"
    replace_once(sources / "WorkspaceVector.as3", ((dirty, """
        public function releaseCloseReplay():void {
            var brush:* = this.brush;
            var jobs:* = brush.fits.jobs;
            var job:* = null;
            var gate:* = null;
            if (jobs.length > 0) {
                job = jobs[0];
                gate = job.closeGate;
                gate.send(1, 1);
            }
        }

""" + dirty),))
    # EN/RU: Keep the gate in the source controls / разместить тестовый канал в обработчике исходников.
    key = "        public function controlsKey(slot:Number, event:*, port:*):Boolean {"
    replace_once(sources / "WorkspaceSources.as3", ((key, key + """
            var closeReplayVectors:* = this.vectors;
            var closeReplayOwner:* = null;
            if (event.keyCode == 123) {
                closeReplayOwner = closeReplayVectors.dirtyInkOwner(0);
                if (closeReplayOwner != null) {
                    closeReplayOwner.releaseCloseReplay();
                }
                return true;
            }"""),))
    staged = work / "out"
    staged.mkdir()
    for name in ("disvm-runtime", "flashvm"):
        (staged / name).symlink_to(out / name, target_is_directory=True)
    assets = staged / "desktop-ide-as3"
    shutil.copytree(out / assets.name, assets)
    subprocess.run((sys.executable, fixture / "build_as3_view.py", assets / "desktop-view.swf",
                    "--disvm", out / "disvm-runtime" / "disvm"), check=True)
    return staged


# EN: Compare the original nested scene and the reopened state in both VM modes.
# RU: Сравнить исходную вложенную сцену и состояние после открытия в обоих режимах VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda path: Path(path).resolve())
    parser.add_argument("--timeout", type=int, default=90)
    parser.add_argument("--mode", action="append", choices=("no-jit", "jit"))
    parser.add_argument("--scenario", action="append", choices=("cancel", "save-close", "discard"))
    args = parser.parse_args()
    with TemporaryDirectory(prefix="as3-nested-close-") as directory:
        root = Path(directory)
        staged = close_assets(args.out, root)
        probe = root / "library.so"
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        driver = Path(__file__).with_name("paired-sdl-as3-library.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, driver, "-o", probe, "-ldl"], check=True)
        original = NESTED.replace("L|PulseArt|1", f"S|1|{SCRIPT.encode().hex()}\nL|PulseArt|1").encode()
        for option in args.mode or ("no-jit", "jit"):
            for scenario in args.scenario or ("cancel", "save-close", "discard"):
                work = root / (option + "-" + scenario)
                work.mkdir()
                path = work / "Scene.svg"
                path.write_bytes(original)
                replay(staged, work, probe, "--" + option, path.name, scenario, args.timeout)
                saved = path.read_bytes()
                if scenario == "save-close":
                    check_saved(saved, NESTED.encode(), CHANGED_SCRIPT)
                    replay(args.out, work, probe, "--" + option, path.name, "verify-save", args.timeout)
                elif saved != original:
                    raise RuntimeError(f"--{option} {scenario}: changed the saved SVG")
                elif scenario == "discard":
                    replay(args.out, work, probe, "--" + option, path.name, "verify-discard", args.timeout)
                if path.read_bytes() != saved or list(work.glob("*.as2")):
                    raise RuntimeError(f"--{option} {scenario}: changed the saved SVG or wrote a loose script")


if __name__ == "__main__":
    main()
