#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Build original Stage render/clock fixtures without Flex.
Собрать исходные проверки Stage render/часов без Flex.
"""
import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from run_asc_trace import asc_timeout, build_imports, movie


def main():
    """Run both authored documents in both ASC modes.
    Выполнить оба исходных документа в двух режимах ASC.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    fixtures = Path(__file__).resolve().parent.parent / "demo"
    with TemporaryDirectory(prefix="flashvm-stage-render-") as work:
        folder = Path(work)
        jar, imports = build_imports(args.ruffle.resolve(), folder)
        for document, extra in (("StageRenderMovie", []), ("StageFrameRateMovie", ["--clock"])):
            local = folder / (document + ".as")
            shutil.copyfile(fixtures / local.name, local)
            for optimized in (False, True):
                command = ["java", "-cp", jar, "macromedia.asc.embedding.Main",
                           "-AS3", "-md", "-import", imports]
                if optimized:
                    command.append("-optimize")
                subprocess.run(command + [local.name], cwd=folder, check=True,
                               timeout=asc_timeout(45))
                abc = local.with_suffix(".abc").read_bytes()
                if not abc:
                    raise ValueError("Empty stage fixture ABC")
                swf = local.with_suffix(".swf")
                # EN: Match the existing Flex fixture authored rate of 24 fps.
                # RU: Сохранить исходную частоту тестового фильма Flex 24 кадра/с.
                swf.write_bytes(movie(abc, "demo." + document, 9, frame_rate=24))
                subprocess.run([args.runner.resolve()] + extra + [swf], cwd=folder,
                               check=True, timeout=60)
                print("PASS Stage owner ASC", document, "optimized=" + str(optimized),
                      flush=True)


if __name__ == "__main__":
    main()
