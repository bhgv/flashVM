#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile the existing Player 9 audio document and run its independent host oracle.
Собрать существующий звуковой документ Player 9 и запустить независимый тест хоста.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "swf10"))
from run_asc_trace import build_imports, movie


def main():
    """Run both ASC variants against the unchanged legacy host runner.
    Выполнить оба варианта ASC через неизменённый прежний тестовый хост.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    source = Path(__file__).with_name("Player9AudioMovie.as").resolve()
    with TemporaryDirectory(prefix="flashvm-player9-audio-") as directory:
        folder = Path(directory)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        for optimized in (False, True):
            local = folder / source.name
            shutil.copyfile(source, local)
            command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
            if optimized:
                command.append("-optimize")
            subprocess.run(command + [local.name], cwd=folder, check=True, timeout=45)
            swf = local.with_suffix(".swf")
            swf.write_bytes(movie(local.with_suffix(".abc").read_bytes(), "demo.Player9AudioMovie", 9))
            subprocess.run([args.runner.resolve(), swf], check=True, timeout=90)
            print(f"Player9AudioMovie optimize={optimized}: legacy metadata, routing and both engines passed", flush=True)


if __name__ == "__main__":
    main()
