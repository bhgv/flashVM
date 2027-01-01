#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify AS3 source in both compiler modes. / Проверить исходник AS3 в обоих режимах компиляции."""
import argparse
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory

from movie import AIR_TARGETS, build, stage


def check(source, runner, compiler, version, require_jit, air=False):
    """Run one source against its adjacent trace. / Проверить исходник по соседней трассе."""
    for optimized in (True, False):
        print("{} SWF {} optimize={}".format(source.name, version, optimized), flush=True)
        with TemporaryDirectory(prefix="flashvm-native-as3-") as work:
            swf = Path(work) / source.with_suffix(".swf").name
            build(compiler, swf, source, version, optimized, air=air)
            movie = stage(swf.read_bytes(), 320, 240, 12, air=air)
            if movie[3] != version:
                raise ValueError("requested SWF {}, got SWF {}".format(version, movie[3]))
            swf.write_bytes(movie)
            command = [runner, "--reference-air", str(version)] if air else [runner, "--reference"]
            command.extend([swf, source.with_suffix(".trace.txt"), "1"])
            if require_jit:
                result = subprocess.run(command, stdout=subprocess.PIPE,
                                        universal_newlines=True)
                print(result.stdout, end="", flush=True)
                result.check_returncode()
                if (not re.search(r"^AVM2 timeline mode 1 on .* 0 native entries$",
                                  result.stdout, re.MULTILINE) or
                        not re.search(r"^AVM2 timeline mode 2 on .* [1-9][0-9]* native entries$",
                                      result.stdout, re.MULTILINE)):
                    raise ValueError("the runner did not report both interpreter and native JIT execution")
            else:
                subprocess.run(command, check=True)


def main():
    """Parse runner options, then check each supplied source. / Разобрать ключи и проверить исходники."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--swf-version", type=int, choices=range(9, 44))
    target.add_argument("--air-swf-version", type=int, choices=AIR_TARGETS)
    parser.add_argument("--require-jit", action="store_true")
    parser.add_argument("sources", type=Path, nargs="+")
    args = parser.parse_args()
    for source in args.sources:
        check(source, args.runner.resolve(), args.compiler, args.swf_version or args.air_swf_version,
              args.require_jit, air=args.air_swf_version is not None)


if __name__ == "__main__":
    main()
