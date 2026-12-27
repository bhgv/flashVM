#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile the original AS3 host movie and require both real engine paths.
Собрать исходный ролик хоста и проверить оба реальных пути исполнения.
"""
import argparse
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests/fixtures/avm2/swf10"))
from run_asc_trace import asc_timeout, build_imports, movie


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--player", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-cursor-host-") as work:
        folder = Path(work)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        code = args.source.read_text(encoding="utf-8")
        marker = "EXPECTED_PERSISTENT:Boolean = true;"
        if code.count(marker) != 1:
            raise ValueError("Expected one host capability marker")
        for driver, supported in (("x11", True), ("dummy", False)):
            case = folder / driver
            case.mkdir()
            source = case / args.source.name
            source.write_text(code if supported else code.replace(marker, marker.replace("true", "false")),
                              encoding="utf-8")
            subprocess.run(["java", "-cp", jar, "macromedia.asc.embedding.Main",
                            "-AS3", "-md", "-import", imports, source.name],
                           cwd=case, check=True, timeout=asc_timeout(45))
            abc = source.with_suffix(".abc").read_bytes()
            if not abc:
                raise ValueError("Empty ABC")
            film = source.with_suffix(".swf")
            film.write_bytes(movie(abc, source.stem, 12))
            env = dict(os.environ, SDL_VIDEODRIVER=driver, SDL_RENDER_DRIVER="software",
                       SDL_AUDIODRIVER="dummy")
            for mode in ("--interpreter", "--jit"):
                result = subprocess.run([args.player.resolve(), mode, "--mute", "--frames", "1",
                                         "--fps", "1000", "--stats", film],
                                        cwd=case, env=env, text=True, capture_output=True, timeout=20)
                output = result.stdout + result.stderr
                print(output, end="")
                result.check_returncode()
                stats = re.search(r"frames=1 native=(\d+) interpreter=(\d+) fallbacks=(\d+)", output)
                if not stats:
                    raise AssertionError("Missing execution statistics")
                native, interpreter, fallback = map(int, stats.groups())
                if (fallback or (mode == "--jit" and not native) or
                        (mode == "--interpreter" and (native or not interpreter))):
                    raise AssertionError((driver, mode, native, interpreter, fallback))
                print("PASS host cursor", driver, mode, "native", native)


if __name__ == "__main__":
    main()
