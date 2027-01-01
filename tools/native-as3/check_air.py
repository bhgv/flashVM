#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Exercise explicit AIR admission across both containers.
Проверить явный допуск AIR для обоих вариантов контейнера.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import zlib

from movie import AIR_TARGETS, build, stage


def verify(compiler, runner, source):
    """Check compiler, stage and loader boundaries. / Проверить границы компилятора, сцены и загрузчика."""
    with TemporaryDirectory(prefix="flashvm-air-") as directory:
        swf = Path(directory) / "root.swf"
        swf.write_bytes(b"untouched")
        rejected = [["--air-swf-version", str(version)] for version in (9, 43, 45, 46, 47, 48, 49, 52)]
        rejected.extend([["--swf-version", str(version)] for version in AIR_TARGETS])
        rejected.extend([["--air-swf-version", "51", "--swf-version", "9"],
                         ["--swf-version", "43", "--air-swf-version", "44"],
                         ["--air-swf-version", "4294967347"], ["--air-swf-version", "051"]])
        for options in rejected:
            result = subprocess.run([compiler, *options, swf, source], stderr=subprocess.PIPE)
            if result.returncode != 2 or swf.read_bytes() != b"untouched":
                raise ValueError("invalid options accepted or output changed: {}".format(options))
        for version in (43, *AIR_TARGETS):
            air = version in AIR_TARGETS
            build(compiler, swf, source, version, True, air=air)
            raw = swf.read_bytes()
            try:
                stage(raw, 320, 240, air=not air)
            except ValueError:
                pass
            else:
                raise ValueError("incorrect stage family accepted")
            fws = stage(raw, 320, 240, 12, air=air)
            if fws[3] != version:
                raise ValueError("wrong output version")
            for movie in (fws, b"C" + fws[1:8] + zlib.compress(fws[8:])):
                swf.write_bytes(movie)
                for target in (43, *AIR_TARGETS):
                    flags = ["--reference"] if target == 43 else ["--reference-air", str(target)]
                    result = subprocess.run([runner, *flags, swf, source.with_suffix(".trace.txt"), "1"],
                                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
                    expected = 0 if version == target else 1
                    if result.returncode != expected:
                        raise ValueError("SWF {} header {}, loader {}, status {}: {!r}".format(
                            version, movie[:3], target, result.returncode, result.stderr))


def main():
    """Read the three build paths. / Прочитать три пути из сборки."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    verify(args.compiler.resolve(), args.runner.resolve(), args.source.resolve())


if __name__ == "__main__":
    main()
