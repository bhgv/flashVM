#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Build original cursor AS3 in SWF 9–12 and exercise the real engines.
Собрать исходный AS3 курсора в SWF 9–12 и проверить оба движка.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from run_asc_trace import asc_timeout, build_imports, movie


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--source", type=Path, required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-cursor-") as work:
        folder = Path(work)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        source = folder / args.source.name
        shutil.copyfile(args.source, source)
        for optimized in (False, True):
            command = ["java", "-cp", jar, "macromedia.asc.embedding.Main",
                       "-AS3", "-md", "-import", imports]
            if optimized:
                command.append("-optimize")
            subprocess.run(command + [source.name], cwd=folder, check=True,
                           timeout=asc_timeout(45))
            abc = source.with_suffix(".abc").read_bytes()
            if not abc:
                raise ValueError("Empty ABC")
            for version in (9, 10, 11, 12):
                swf = source.with_suffix(".swf")
                swf.write_bytes(movie(abc, source.stem, version))
                subprocess.run([args.runner.resolve(), swf], cwd=folder,
                               check=True, timeout=60)


if __name__ == "__main__":
    main()
