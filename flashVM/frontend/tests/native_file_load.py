#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise local SWF10 loads through a real chooser and SDL owner loop.
RU: Проверить локальное чтение SWF10 через диалог SWF или GTK и цикл SDL-владельца.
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

COMPONENT = Path(__file__).resolve().parents[2]  # FlashVM component root / Корень компонента.
sys.path.insert(0, str(COMPONENT / "tests/fixtures/avm2/swf10"))
from run_asc_trace import build_imports, movie

SOURCE = COMPONENT / "examples/actionscript/swf10_native_file_load/NativeFileLoadTutorial.as"
GREEN = (24, 196, 109)  # Successful load plus fenced cancel / Проверенная загрузка и отмена.
AMBER = (226, 168, 70)  # Cancelled chooser / Отмена выбора.
RED = (201, 20, 59)     # Sticky script failure / Ошибка сценария.


def compile_movie(compiler, folder, optimized):
    """EN: Use pinned ASC imports to build the actual 32x32 document SWF.
    RU: Собрать настоящий SWF 32x32 с закреплёнными импортами ASC.
    """
    folder.mkdir()
    source = folder / SOURCE.name
    shutil.copyfile(SOURCE, source)
    jar, imports = compiler
    command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
    if optimized:
        command.append("-optimize")
    subprocess.run(command + [source.name], cwd=folder, check=True, timeout=45)
    output = source.with_suffix(".swf")
    output.write_bytes(movie(source.with_suffix(".abc").read_bytes(), source.stem, 10, 32, 32))
    return output


def wait_color(process, color, timeout):
    """EN: Capture X11 pixels; only the authored result establishes success.
    RU: Проверить пиксели X11; успех устанавливает только результат самого SWF.
    """
    from PIL import ImageGrab
    end = time.monotonic() + timeout
    while time.monotonic() < end and process.poll() is None:
        image = ImageGrab.grab(xdisplay=os.environ["DISPLAY"]).convert("RGB")
        colors = dict((rgb, count) for count, rgb in image.getcolors(image.width * image.height))
        if colors.get(RED, 0) >= 400:
            raise RuntimeError("SWF painted failure")
        if colors.get(color, 0) >= 400:
            return True
        time.sleep(0.1)
    return False


def check_dialog(report, mode):
    """Check the isolated VM independently. / Проверить отдельную VM независимо."""
    if not is_swf_chooser():
        return
    matches = re.findall(r"FileWindow native=(\d+) interpreter=(\d+) fallback=(\d+)", report)
    if len(matches) != 1:
        raise RuntimeError(("Missing or repeated dialog", report))
    native, interpreted, fallback = map(int, matches[0])
    if fallback or (mode == "--jit" and (not native or interpreted)) or (
            mode == "--no-jit" and (native or not interpreted)):
        raise RuntimeError(("Unexpected dialog execution mode", mode, matches))


def run_case(player, swf, mode, display, profile, selection, color):
    """EN: Select the real local path (or Escape), confirm rendered result and engine statistics.
    RU: Выбрать настоящий локальный файл (или Escape), проверить пиксели и статистику движка.
    """
    print("Testing", swf, mode, profile.name, flush=True)
    profile.mkdir()
    env = dict(os.environ, SDL_VIDEODRIVER="x11", SDL_RENDER_DRIVER="software", GTK_USE_PORTAL="0",
               GSETTINGS_BACKEND="memory", FLASHVM_DIALOG_STATS="1",
               XDG_DATA_HOME=str(profile),
               XDG_CONFIG_HOME=str(profile))
    chooser_env(env)
    process = subprocess.Popen([player, mode, "--mute", "--fps", "30", "--frames", "300", "--stats", swf],
                               env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        window = display.find(swf.name.encode(), process.pid)
        # EN: X11 can map SDL before the SWF has drawn its first interactive frame.
        # RU: SDL может показать окно X11 до первого интерактивного кадра SWF.
        if not wait_color(process, (36, 72, 106), 6):
            raise RuntimeError("SWF did not display the initial blue panel")
        time.sleep(0.15)
        display.click(window)
        chooser = display.find(b"FlashVM: Select")
        check_no_gtk(process)
        display.choose(chooser, selection)
        if env.get("FLASHVM_FILE_CHOOSER") == "gtk3" and not wait_color(process, color, 1.5) and display.visible(chooser, False):
            display.finish(selection is None)
        if not wait_color(process, color, 5):
            raise RuntimeError("Expected color not rendered after native chooser")
        stdout, stderr = process.communicate(timeout=18)
        report = stderr.decode(errors="replace")
        print(report, end="")
        check_dialog(report, mode)
        counts = re.search(r"frames=(\d+) native=(\d+) interpreter=(\d+)", report)
        if process.returncode or not counts or (mode == "--jit" and int(counts[2]) == 0) or (
                mode == "--no-jit" and (int(counts[2]) != 0 or int(counts[3]) == 0)):
            raise RuntimeError((mode, process.returncode, report, stdout))
    finally:
        if process.poll() is None:
            process.kill()
        if sys.exc_info()[0] is not None:
            stdout, stderr = process.communicate(timeout=5)
            print(stderr.decode(errors="replace"), file=sys.stderr)


def main():
    """EN: Require an explicitly dedicated X11 display; test two compiler variants and modes.
    RU: Требовать отдельный X11; проверить два варианта компилятора и оба режима.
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
        raise RuntimeError("Native load acceptance requires JIT")
    display = Display()
    try:
        with tempfile.TemporaryDirectory(prefix="flashvm-local-load-") as root:
            folder = Path(root)
            binary = folder / "sample.bin"
            binary.write_bytes(bytes((65, 0, 66, 255)))
            empty = folder / "empty.bin"
            empty.write_bytes(b"")
            imports = folder / "imports"
            imports.mkdir()
            compiler = build_imports(args.ruffle.resolve(), imports)
            for optimized in (False, True):
                swf = compile_movie(compiler, folder / ("opt" + str(int(optimized))), optimized)
                for mode in ("--no-jit", "--jit"):
                    for i, (selection, color) in enumerate(((binary, GREEN), (empty, GREEN), (None, AMBER))):
                        run_case(player, swf, mode, display, folder / (str(int(optimized)) + mode + str(i)),
                                 selection, color)
    finally:
        display.x.XCloseDisplay(display.handle)
    print("Native SWF10 local load: 12 successful runs with both compiler variants and engines")


if __name__ == "__main__":
    main()
