#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile the complete pinned external perspective_projection fixture.
Собрать полный закреплённый внешний тест perspective_projection.

The authored SWF extent is 300x200; source and expected output are unchanged.
Compare numeric fields within binary32 tolerance, all other text exactly.
Размер кадра 300x200; исходник и ожидаемый вывод не изменяются.
Числа сравниваются с допуском binary32, остальные строки точно.
"""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from run_asc_trace import build_imports, check_source


def main():
    """Verify both ASC settings and both engines. / Проверить оба режима ASC и оба движка."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    source = args.ruffle.resolve() / "tests/tests/swfs/avm2/perspective_projection/Test.as"
    if '[SWF(width="300", height="200")]' not in source.read_text(encoding="utf-8"):
        raise ValueError("Unexpected authored reference frame")
    with TemporaryDirectory(prefix="flashvm-projection-oracle-") as directory:
        compiler = build_imports(args.ruffle.resolve(), Path(directory))
        for optimized in (False, True):
            check_source(source, args.runner.resolve(), 10, compiler, optimized,
                         oracle=True, width=300, height=200, numeric=True)


if __name__ == "__main__":
    main()
