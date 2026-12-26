#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Exercise real standalone SWF windows on an isolated X11 display.
Проверить самостоятельные SWF на отдельном дисплее X11.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from PIL import ImageGrab, ImageChops

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "flashVM/frontend/tests"))
from native_file_chooser import Display


def capture():
    """Capture the whole dedicated screen. / Получить снимок выделенного экрана."""
    return ImageGrab.grab(xdisplay=os.environ["DISPLAY"]).convert("RGB")


def count(image, rgb):
    """Count solid-color pixels. / Подсчитать однотонные пиксели."""
    return dict((color, n) for n, color in image.getcolors(image.width * image.height)).get(rgb, 0)


def wait_pixels(process, color, minimum=100):
    """Require visible authored pixels before acting. / Дождаться пикселей фильма."""
    end = time.monotonic() + 4
    while time.monotonic() < end and process.poll() is None:
        if count(capture(), color) >= minimum:
            return
        time.sleep(0.10)
    raise RuntimeError(("Missing color", color))


def check_one(player, path, mode, display):
    """Drive the same visible movie in both execution modes.
    Управлять тем же видимым фильмом в обоих режимах исполнения.
    """
    child = subprocess.Popen([player, mode, "--mute", "--fps", "30", "--frames", "210", "--stats", path],
                             env=dict(os.environ, SDL_VIDEODRIVER="x11", SDL_RENDER_DRIVER="software"),
                             stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    try:
        window = display.find(path.name.encode())
        if path.stem == "ListView":
            wait_pixels(child, (48, 68, 91))
            display.click(window, 250, 50)
            wait_pixels(child, (51, 109, 115))
        elif path.stem == "VectorEditor":
            wait_pixels(child, (247, 250, 255))
            for x, y in ((60, 60), (200, 80), (140, 180), (60, 60)):
                display.click(window, x, y)
                time.sleep(0.15)
            wait_pixels(child, (17, 108, 130))
        elif path.stem == "CodeEditor":
            wait_pixels(child, (247, 250, 255))
            time.sleep(0.3)
            display.click(window, 150, 100)
            before = capture()
            for key in ("End", "Return", "v", "a", "r"):
                display.key(key, 1)
                display.key(key, 0)
                display.x.XSync(display.handle, 0)
                time.sleep(0.10)
            after = capture()
            if ImageChops.difference(before, after).getbbox() is None:
                raise RuntimeError("The editor did not repaint")
            # EN/RU: Exact blue style pixels / точные пиксели синего стиля.
            old = count(before, (22, 92, 164))
            new = count(after, (22, 92, 164))
            if new <= old:
                raise RuntimeError(("The new keyword was not highlighted", old, new))
        else:
            wait_pixels(child, (27, 49, 89))
        stdout, stderr = child.communicate(timeout=15)
        result = stderr.decode(errors="replace") + stdout.decode(errors="replace")
        counts = re.search(r"frames=(\d+) native=(\d+) interpreter=(\d+) fallbacks=(\d+)", result)
        if child.returncode or not counts:
            raise RuntimeError(result)
        frames, native, interpreted, fallback = map(int, counts.groups())
        if frames != 210 or fallback or (mode == "--jit" and (not native or interpreted)) or (
                mode == "--no-jit" and (native or not interpreted)):
            raise RuntimeError(result)
        print(path.name, mode, counts.group(0), flush=True)
    finally:
        if child.poll() is None:
            child.kill()
            stdout, stderr = child.communicate(timeout=5)
            print(stderr.decode(errors="replace"), file=sys.stderr)


def main():
    """Require an isolated X11 display. / Требовать отдельный X11."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--player", type=Path, required=True)
    parser.add_argument("--movies", type=Path, required=True)
    args = parser.parse_args()
    if not os.environ.get("FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"):
        raise RuntimeError("Set FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY on dedicated X11")
    os.environ["DISPLAY"] = os.environ["FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY"]
    display = Display()
    try:
        for name in ("CodeEditor", "ListView", "MarkdownView", "SvgView", "VectorEditor"):
            for mode in ("--jit", "--no-jit"):
                check_one(args.player.resolve(), (args.movies / (name + ".swf")).resolve(), mode, display)
    finally:
        display.x.XCloseDisplay(display.handle)


if __name__ == "__main__":
    main()
