#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Drive an explicitly supplied V4L2 source through an AS2 Video instance.
RU: Проверить явно выбранный источник V4L2 через экземпляр AS2 Video.
"""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile

from async_loading import get, when
from child_loading import push, require
from movie_loader_class import fail, invoke, store
from smoke import rect, tag


def movie(device=None, resize=None):
    """EN: Assert an empty camera list or the capture's metadata and rendered pixels.
    RU: Проверить пустой список камер либо метаданные и отрисованный кадр.
    """
    header = rect(0, 640, 0, 640) + struct.pack("<HH", 30 * 256, 3)
    video = tag(60, struct.pack("<HHHHBB", 1, 0, 32, 32, 0, 0))
    placement = tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    names = store("_root.cameraNames", get("Camera") + push("names") + b"\x4e")
    if not device:
        frames = (names + require("_root.cameraNames.length", 0) + b"\x07", b"", b"")
    else:
        setup = names + require("_root.cameraNames.length", 1) + require("_root.cameraNames.0", device)
        setup += store("_root.input", invoke("Camera", "get"))
        setup += invoke("_root.display", "attachVideo", get("_root.input")) + b"\x17"
        setup += store("_root.count", push(0))
        # A transparent sentinel distinguishes a live drawn image from the empty Video.
        bitmap = push(0, 1, 8, 8, 4) + get("flash.display") + push("BitmapData") + b"\x53"
        setup += store("_root.bitmap", bitmap)
        tick = store("_root.count", get("_root.count") + push(1) + b"\x47")
        tick += when(get("_root.count") + push(55) + b"\x67", fail("V4L2 frame deadline"))
        ready = get("_root.input.width") + push(0) + b"\x67"
        ready += get("_root.input.height") + push(0) + b"\x67\x10"
        ready += get("_root.input.muted") + b"\x12\x10"
        if resize:
            width, height = resize
            setup += store("_root.modeRequested", push(0))
            request = invoke("_root.input", "setMode", push(width), push(height), push(15), push(1)) + b"\x17"
            request += store("_root.modeRequested", push(1))
            initial = ready + get("_root.modeRequested") + b"\x12\x10"
            tick += when(initial, request)
            ready += get("_root.input.width") + push(width) + b"\x66\x10"
            ready += get("_root.input.height") + push(height) + b"\x66\x10"
            ready += get("_root.modeRequested") + b"\x10"
        ready += get("_root.input.currentFps") + push(0) + b"\x67\x10"
        check = invoke("_root.bitmap", "draw", get("_root.display")) + b"\x17"
        sample = invoke("_root.bitmap", "getPixel32", push(4), push(4))
        check += when(sample + push(0) + b"\x66", fail("V4L2 pixels did not reach Video"))
        check += b"\x07"
        tick += when(ready, check)
        frames = (setup, tick, b"\x81\x02\0\x01\0\x06")
    body = header + video + placement
    body += b"".join(tag(12, actions + b"\0") + tag(1) for actions in frames) + tag(0)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def main():
    """EN: Test an empty camera list or capture on the selected V4L2 source.
    RU: Проверить пустой список камер или захват на выбранном источнике V4L2.
    """
    player, mode, *options = sys.argv[1:]
    if options not in ([], ["ungranted"]):
        raise SystemExit("expected an optional ungranted scenario")
    if mode == "--jit" and b"jit_backend=available" not in subprocess.check_output([player, "--version"]):
        return 77
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
    if options == ["ungranted"]:
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "ungranted.swf"
            path.write_bytes(movie())
            subprocess.run([player, mode, "--mute", "--frames", "3", str(path)], env=env, timeout=10, check=True)
        return 0

    device = os.environ.get("FLASHVM_TEST_V4L2_DEVICE")
    if not device:
        print("Set FLASHVM_TEST_V4L2_DEVICE to run the capture case")
        return 77
    if not Path(device).exists():
        raise SystemExit(f"Configured V4L2 test device is unavailable: {device}")
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "camera.swf"
        path.write_bytes(movie(device))
        subprocess.run([player, mode, "--mute", "--camera", device, "--frames", "120", str(path)],
                       env=env, timeout=12, check=True)
        resize = os.environ.get("FLASHVM_TEST_V4L2_RESIZE")
        if resize:
            width, height = (int(value) for value in resize.split("x"))
            path.write_bytes(movie(device, (width, height)))
            subprocess.run([player, mode, "--mute", "--camera", device, "--frames", "120", str(path)],
                           env=env, timeout=12, check=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
