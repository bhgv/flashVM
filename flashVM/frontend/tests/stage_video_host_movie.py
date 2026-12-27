#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Source-build the desktop StageVideo policy sample and run on SDL dummy.
RU: Собрать пример политики StageVideo desktop из исходников и запустить SDL dummy.
"""
import argparse
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

COMPONENT = Path(__file__).resolve().parents[2]  # EN: Component root. RU: Корень компонента.
sys.path.insert(0, str(COMPONENT / "tests/fixtures/avm2/swf10"))
from run_asc_trace import asc_timeout, build_imports, movie


def compile_movie(compiler, source, folder, optimized, version):
    """EN: Copy source and build one SWF, borrowing the verified ASC imports.
    RU: Скопировать исходник и собрать SWF по проверенным импортам ASC."""
    folder.mkdir()
    local = folder / source.name
    shutil.copyfile(source, local)
    jar, imports = compiler
    command = ["java", "-cp", jar, "macromedia.asc.embedding.Main",
               "-AS3", "-md", "-import", imports]
    if optimized:
        command.append("-optimize")
    subprocess.run(command + [local.name], cwd=folder, check=True, timeout=asc_timeout(45))
    abc = local.with_suffix(".abc").read_bytes()
    if not abc:
        raise ValueError("Empty StageVideo ABC")
    swf = local.with_suffix(".swf")
    swf.write_bytes(movie(abc, local.stem, version))
    return swf


def run_movie(player, swf, mode):
    """EN: Require one real presentation and execution stats, without devices.
    RU: Требовать один реальный вывод и счётчики исполнения без устройств."""
    env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
               SDL_AUDIODRIVER="dummy")
    result = subprocess.run([player, mode, "--mute", "--frames", "1",
                             "--fps", "1000", "--stats", swf],
                            cwd=swf.parent, env=env, text=True, capture_output=True, timeout=20)
    output = result.stdout + result.stderr
    print(output, end="")
    result.check_returncode()
    stats = re.search(r"frames=1 native=(\d+) interpreter=(\d+) fallbacks=(\d+)", output)
    if not stats:
        raise ValueError("Missing desktop execution stats")
    native, interpreter, fallback = map(int, stats.groups())
    if fallback or (mode == "--jit" and not native) or (mode == "--interpreter" and (native or not interpreter)):
        raise ValueError((mode, native, interpreter, fallback))
    print("PASS desktop StageVideo", swf.parent.name, mode, native, interpreter)


def main():
    """EN: Build both ASC modes and containers, checking every available VM engine.
    RU: Собрать оба режима ASC и контейнера, проверить все доступные движки VM."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--player", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    args = parser.parse_args()
    player = args.player.resolve()
    metadata = subprocess.check_output([player, "--version"], text=True, timeout=10)
    engines = ["--interpreter"]
    if "jit_backend=available" in metadata:
        engines.append("--jit")
    with TemporaryDirectory(prefix="flashvm-stage-video-desktop-") as work:
        folder = Path(work)
        compiler = build_imports(args.ruffle.resolve(), folder)
        for version in (11, 12):
            for optimized in (False, True):
                swf = compile_movie(compiler, args.source.resolve(),
                                    folder / f"swf{version}-{optimized}", optimized, version)
                for mode in engines:
                    run_movie(player, swf, mode)


if __name__ == "__main__":
    main()
