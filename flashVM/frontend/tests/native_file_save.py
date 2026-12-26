#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise local SWF10 SAVE through SWF or GTK and read back actual output.
RU: Проверить запись SWF10 через SWF или GTK и прочитать фактический файл.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile
import time

from native_file_chooser import Display, chooser_env, is_swf_chooser, check_no_gtk
from native_file_load import check_dialog, wait_color

COMPONENT = Path(__file__).resolve().parents[2]  # FlashVM component / Компонент.
sys.path.insert(0, str(COMPONENT / "tests/fixtures/avm2/swf10"))
from run_asc_trace import build_imports, movie

SOURCE = COMPONENT / "examples/actionscript/swf10_native_file_save/NativeFileSaveTutorial.as"
GREEN = (24, 196, 109)  # Completed / Завершено.
AMBER = (226, 168, 70)  # Cancelled / Отменено.


def compile_movie(compiler, folder, optimized, automatic=False):
    """Build the exact 32x32 movie. / Собрать точный SWF 32x32."""
    folder.mkdir()
    source = folder / SOURCE.name
    if automatic:
        # EN: Invoke the same application method from initialization, with no XTest input.
        # RU: Вызвать тот же метод при инициализации без ввода XTest.
        marker = "            addEventListener(Event.EXIT_FRAME, settle);"
        content = SOURCE.read_text()
        assert content.count(marker) == 1
        source.write_text(content.replace(marker, marker + "\n            beginSave(false, 4);"))
    else:
        shutil.copyfile(SOURCE, source)
    jar, imports = compiler
    command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
    if optimized:
        command.append("-optimize")
    subprocess.run(command + [source.name], cwd=folder, check=True, timeout=45)
    output = source.with_suffix(".swf")
    output.write_bytes(movie(source.with_suffix(".abc").read_bytes(), source.stem, 10, 32, 32))
    return output


def run_case(player, swf, mode, display, profile, kind):
    """Select the isolated destination; check pixels, exact bytes and native entries.
    Выбрать изолированное назначение, проверить пиксели, байты и нативные входы.
    """
    print("Testing", swf, mode, profile.name, flush=True)
    profile.mkdir()
    destination = profile / "snapshot.bin"
    env = dict(os.environ, SDL_VIDEODRIVER="x11", SDL_RENDER_DRIVER="software", GTK_USE_PORTAL="0",
               GSETTINGS_BACKEND="memory", FLASHVM_DIALOG_STATS="1",
               HOME=str(profile),
               XDG_DATA_HOME=str(profile / ".data"), XDG_CONFIG_HOME=str(profile / ".config"))
    chooser_env(env)
    process = subprocess.Popen([player, mode, "--mute", "--fps", "30", "--frames", "300", "--stats", swf],
                               cwd=profile, env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        if kind != "auto":
            window = display.find(swf.name.encode(), process.pid)
            # EN: X11 can map SDL before the SWF has drawn its first interactive frame.
            # RU: SDL может показать окно X11 до первого интерактивного кадра SWF.
            if not wait_color(process, (36, 72, 106), 6):
                raise RuntimeError("SWF did not display the initial blue panel")
            time.sleep(0.15)
            display.click(window, 24 if kind == "open-cancel" else 12, 24 if kind == "empty" else 12)
        chooser = display.find(b"FlashVM: Save a file")
        check_no_gtk(process)
        if kind == "chooser-cancel":
            display.choose(chooser, None)
        elif kind == "empty" and is_swf_chooser():
            # EN: Wait for the mapped dialog's initial widget frame before clicking.
            # RU: Дождаться первого кадра виджета в показанном окне до щелчка.
            time.sleep(0.85)
            display.click(chooser, 50, 120)
        else:
            display.confirm(chooser)
        color = AMBER if kind.endswith("cancel") else GREEN
        if env.get("FLASHVM_FILE_CHOOSER") == "gtk3" and not wait_color(process, color, 1.5) and display.visible(chooser, False):
            display.finish(kind == "chooser-cancel")
        if not wait_color(process, color, 5):
            raise RuntimeError("Expected color not rendered after local save")
        stdout, stderr = process.communicate(timeout=18)
        report = stderr.decode(errors="replace")
        print(report, end="")
        check_dialog(report, mode)
        counts = re.search(r"frames=(\d+) native=(\d+) interpreter=(\d+)", report)
        if process.returncode or not counts or (mode == "--jit" and (int(counts[2]) == 0 or int(counts[3]) != 0)) or (
                mode == "--no-jit" and (int(counts[2]) != 0 or int(counts[3]) == 0)):
            raise RuntimeError((mode, process.returncode, report, stdout))
        if kind.endswith("cancel"):
            if destination.exists():
                raise RuntimeError("Cancelled save published a file")
        elif destination.read_bytes() != (b"" if kind == "empty" else bytes((65, 0, 66, 255))):
            raise RuntimeError("The exact snapshot bytes were not published")
    finally:
        if process.poll() is None:
            process.kill()
        if sys.exc_info()[0] is not None:
            stdout, stderr = process.communicate(timeout=5)
            print(stderr.decode(errors="replace"), file=sys.stderr)


def main():
    """Require dedicated X11; run two ASC variants and both engines.
    Требовать отдельный X11, две сборки ASC и оба режима.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--player", required=True, type=Path)
    parser.add_argument("--ruffle", required=True, type=Path)
    args = parser.parse_args()
    if not os.environ.get("FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"):
        raise SystemExit(77)
    os.environ["DISPLAY"] = os.environ["FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"]
    player = args.player.resolve()
    if b"jit_backend=available" not in subprocess.check_output([player, "--version"]):
        raise RuntimeError("Native SAVE acceptance requires JIT")
    display = Display()
    try:
        with tempfile.TemporaryDirectory(prefix="flashvm-local-save-") as root:
            folder = Path(root)
            imports = folder / "imports"
            imports.mkdir()
            compiler = build_imports(args.ruffle.resolve(), imports)
            for optimized in (False, True):
                swf = compile_movie(compiler, folder / ("opt" + str(int(optimized))), optimized)
                auto = compile_movie(compiler, folder / ("auto" + str(int(optimized))), optimized, automatic=True)
                for mode in ("--no-jit", "--jit"):
                    run_case(player, auto, mode, display, folder / (str(int(optimized)) + mode + "auto"), "auto")
                    for kind in ("binary", "empty", "chooser-cancel", "open-cancel"):
                        run_case(player, swf, mode, display, folder / (str(int(optimized)) + mode + kind), kind)
    finally:
        display.x.XCloseDisplay(display.handle)
    print("Native SWF10 local SAVE: 20 runs with both compiler variants and engines")


if __name__ == "__main__":
    main()
