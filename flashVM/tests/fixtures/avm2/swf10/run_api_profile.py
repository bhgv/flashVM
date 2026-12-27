#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile one static and one reflective AS3 movie; test both actual containers.
Собрать статический и рефлективный AS3-ролики; проверить оба контейнера.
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
    parser.add_argument("--reflect", type=Path, required=True)
    args = parser.parse_args()
    cases = (("--static", Path(__file__).with_name("SampleDataEventMovie.as")),
             ("--reflect", args.reflect.resolve()))
    with TemporaryDirectory(prefix="flashvm-api-profile-") as work:
        folder = Path(work)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        for option, source in cases:
            for optimized in (False, True):
                local = folder / source.name
                shutil.copyfile(source, local)
                command = ["java", "-cp", jar, "macromedia.asc.embedding.Main",
                           "-AS3", "-md", "-import", imports]
                if optimized:
                    command.append("-optimize")
                subprocess.run(command + [local.name], cwd=folder, check=True,
                               timeout=asc_timeout(45))
                abc = local.with_suffix(".abc").read_bytes()
                if not abc:
                    raise ValueError("Empty ABC")
                # EN: The exact same ABC is evaluated in SWF 9 and SWF 10.
                # RU: В SWF 9 и SWF 10 проверяется один и тот же ABC.
                for version in (9, 10):
                    swf = local.with_suffix(".swf")
                    swf.write_bytes(movie(abc, source.stem, version))
                    subprocess.run([args.runner.resolve(), option, swf,
                                    source.with_suffix(".trace.txt")], cwd=folder,
                                   check=True, timeout=45)


if __name__ == "__main__":
    main()
