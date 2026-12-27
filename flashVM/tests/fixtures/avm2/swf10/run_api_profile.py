#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile one static and one reflective AS3 movie; test five versions in FWS and CWS.
Собрать статический и рефлективный AS3-ролики; проверить пять версий в FWS и CWS.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
import zlib
from tempfile import TemporaryDirectory
from run_asc_trace import asc_timeout, build_imports, movie


def main():
    """Compile both sources, exercise all versions and profiles, fail on runner errors.
    Собрать оба исходника, проверить версии и профили; ошибка раннера прерывает тест.
    """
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
                # EN: Use identical ABC in both encodings and all five versions.
                # RU: Один и тот же ABC во всех пяти версиях и обоих форматах.
                for version in (9, 10, 11, 12, 13):
                    swf = local.with_suffix(".swf")
                    fws = movie(abc, source.stem, version)
                    for payload in (fws, b"C" + fws[1:8] + zlib.compress(fws[8:])):
                        swf.write_bytes(payload)
                        subprocess.run([args.runner.resolve(), option, swf,
                                        source.with_suffix(".trace.txt")], cwd=folder,
                                       check=True, timeout=45)


if __name__ == "__main__":
    main()
