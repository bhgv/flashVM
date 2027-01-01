# Copyright (c) 2027 bhgv
"""Check both sides of the GraphicsPathCommand version boundary.
Проверить допуск GraphicsPathCommand на границе версий.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from movie import build, stage


def main():
    """Check compiler diagnostics and runtime admission independently.
    Проверить отдельно диагностику компилятора и допуск проигрывателя.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-graphics-gate-") as work:
        swf = Path(work) / "graphics.swf"
        for optimize in (False, True):
            build(args.compiler, swf, args.source, 10, optimize)
            original = swf.read_bytes()
            if original[3] != 10:
                raise RuntimeError("expected SWF 10")
            flags = [] if optimize else ["--no-optimize"]
            rejected = subprocess.run([args.compiler.resolve(), "--swf-version", "9", *flags, swf, args.source],
                                      stderr=subprocess.PIPE)
            if (rejected.returncode != 1 or swf.read_bytes() != original or
                    b"target profile 900: flash.display.GraphicsPathCommand" not in rejected.stderr):
                raise RuntimeError((rejected.returncode, rejected.stderr))
            # EN: Keep the SWF 10 ABC intact. The verifier must reject the older header before trace.
            # RU: Сохранить ABC из SWF 10. Верификатор должен отказать до trace по старому заголовку.
            movie = bytearray(stage(original, 320, 240, 12))
            movie[3] = 9
            swf.write_bytes(movie)
            subprocess.run([args.runner.resolve(), "--unsupported-reference", swf,
                            args.source.with_suffix(".trace.txt"), "1"], check=True)


if __name__ == "__main__":
    main()
