#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Build a Player 9 trace fixture with Flex and verify it in both engines.
Собрать проверку трассы Player 9 через Flex и сверить её в обоих движках.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def main():
    """Resolve the supplied build inputs and compare one generated first frame.
    Найти переданные файлы сборки и сравнить один сгенерированный первый кадр.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mxmlc", type=Path, required=True)
    parser.add_argument("--playerglobal", type=Path, required=True)
    parser.add_argument("--optimized", choices=("true", "false"), required=True)
    parser.add_argument("source", type=Path)
    parser.add_argument("trace", type=Path)
    parser.add_argument("runner", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-player9-trace-") as directory:
        movie = Path(directory) / "trace.swf"
        subprocess.run(
            [
                args.mxmlc.resolve(),
                "-load-config=",
                f"-compiler.external-library-path={args.playerglobal.resolve()}",
                f"-compiler.source-path={args.source.resolve().parent.parent}",
                f"-compiler.optimize={args.optimized}",
                "-compiler.omit-trace-statements=false",
                "-compiler.debug=false",
                "-target-player=9.0.0",
                "-swf-version=9",
                f"-output={movie}",
                args.source.resolve(),
            ],
            check=True,
            timeout=30,
        )
        subprocess.run([args.runner.resolve(), "--reference", movie, args.trace.resolve(), "1"],
                       check=True, timeout=30)


if __name__ == "__main__":
    main()
