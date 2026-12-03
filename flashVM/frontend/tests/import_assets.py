#!/usr/bin/env python3
"""Copyright (c) 2026 bhgv.

Play local SWF library imports through the stock desktop player.
Проверка импорта локальной библиотеки штатным настольным плеером.
"""

import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

from child_loading import push, require
from smoke import rect, tag


def movie(tags, frames, compressed=False):
    """EN: Frame tags as FWS or CWS. RU: Оформить теги как FWS или CWS."""
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, frames)
    body += tag(69, bytes(4)) + tags + tag(0)
    length = struct.pack("<I", 8 + len(body))
    return b"CWS\x08" + length + zlib.compress(body) if compressed else b"FWS\x08" + length + body


def shared_movie():
    """EN: Export a sprite, with a sentinel on the library root.
    RU: Экспортировать спрайт с проверочным действием в корне библиотеки.
    """
    marker = push("marker", "from shared library") + b"\x1d\0"
    sprite = struct.pack("<HH", 2, 1) + tag(12, marker) + tag(1) + tag(0)
    export = struct.pack("<HH", 1, 2) + b"tile\0"
    fail = push("library root must stay idle") + b"\x2a\0"
    return movie(tag(39, sprite) + tag(56, export) + tag(12, fail) + tag(1), 1, compressed=True)


def startup():
    """EN: Load and play the exported sprite, then check its local script state.
    RU: Загрузить и проиграть спрайт, затем проверить локальное состояние скрипта.
    """
    reference = b"assets/tiles.swf\0\x01\x00" + struct.pack("<HH", 1, 5) + b"tile\0"
    placement = b"\x26" + struct.pack("<HH", 1, 5) + b"\0tile\0"
    checks = require("_root.tile.marker", "from shared library") + b"\x07\0"
    return movie(tag(71, reference) + tag(26, placement) + tag(1) + tag(12, checks) + tag(1), 2)


def run(player, mode, movie_path, loads, env):
    """EN: Run the timed player on movie_path. RU: Запустить плеер с movie_path и ограничением времени."""
    return subprocess.run(
        [player, mode, "--mute", "--fps", "120", "--once", "--loads", str(loads), str(movie_path)],
        env=env,
        capture_output=True,
        text=True,
        timeout=20,
    )


def main():
    """EN: Verify local asset resolution and the load budget. RU: Проверить путь и бюджет загрузок."""
    player, mode = sys.argv[1:]
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        (root / "assets").mkdir()
        (root / "assets/tiles.swf").write_bytes(shared_movie())
        path = root / "main.swf"
        path.write_bytes(startup())
        result = run(player, mode, path, 2, env)
        if mode == "--jit" and "requested JIT backend unavailable" in result.stderr:
            return 77
        if result.returncode:
            raise RuntimeError(result.stderr)
        result = run(player, mode, path, 1, env)
        if not result.returncode or "scene import" not in result.stderr:
            raise RuntimeError("the load budget must prevent importing the library")
    return 0


if __name__ == "__main__":
    sys.exit(main())
