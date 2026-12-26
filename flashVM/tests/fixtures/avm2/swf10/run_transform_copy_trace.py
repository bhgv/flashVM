#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify the Copy2D/Copy3D methods of the pinned external geom_transform test.
Проверить методы Copy2D/Copy3D закреплённого внешнего теста geom_transform.

Only the original two complete methods and corresponding reference lines are
used, not the unrelated image comparisons or other parts of geom_transform.
Используются только два исходных полных метода и соответствующие строки
эталона, а не другие части geom_transform или сравнение изображений.
"""
import argparse
from pathlib import Path
from tempfile import TemporaryDirectory

from run_asc_trace import build_imports, check_source


def extract_method(source, name):
    """Select a complete method with balanced braces. / Выделить весь метод."""
    marker = f"private function {name}()"
    if source.count(marker) != 1:
        raise ValueError(f"Unexpected reference method {name}")
    start = source.index(marker)
    brace = source.index("{", start)
    nesting = 1
    for end in range(brace + 1, len(source)):
        if source[end] == "{":
            nesting += 1
        elif source[end] == "}":
            nesting -= 1
            if nesting == 0:
                return source[start:end + 1]
    raise ValueError(f"Unclosed reference method {name}")


def main():
    """Compile both ASC settings and compare both engines. / Проверить ASC и оба движка."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    args = parser.parse_args()
    external = args.ruffle.resolve() / "tests/tests/swfs/avm2/geom_transform"
    source = (external / "Test.as").read_text(encoding="utf-8")
    output = (external / "output.txt").read_text(encoding="utf-8")
    if '[SWF(width="500", height="500")]' not in source:
        raise ValueError("Unexpected authored reference frame")
    if output.count("// Copy2D\n") != 1 or output.count("// Copy3D\n") != 1:
        raise ValueError("Unexpected reference trace headings")
    start = output.index("// Copy2D\n")
    third = output.index("// Copy3D\n", start)
    # EN: The original Copy3D trace has one heading and six result lines.
    # RU: Исходная трасса Copy3D имеет заголовок и шесть строк результатов.
    tail = output[third:].splitlines()
    if len(tail) < 7 or not tail[6].startswith("sprite2.transform.matrix3D.rawData "):
        raise ValueError("Unexpected Copy3D reference structure")
    expected = output[start:third] + "\n".join(tail[:7]) + "\n"
    wrapper = """package {
    import flash.display.*;
    import flash.geom.*;
    public class CopyReference extends MovieClip {
        public function CopyReference() {
            super();
            testCopy2D();
            trace("");
            testCopy3D();
        }
        """ + extract_method(source, "testCopy2D") + "\n        " + extract_method(source, "testCopy3D") + "\n    }\n}\n"
    with TemporaryDirectory(prefix="flashvm-transform-copy-oracle-") as directory:
        folder = Path(directory)
        local = folder / "CopyReference.as"
        local.write_text(wrapper, encoding="utf-8")
        local.with_name("output.txt").write_text(expected, encoding="utf-8")
        compiler = build_imports(args.ruffle.resolve(), folder)
        for optimized in (False, True):
            check_source(local, args.runner.resolve(), 10, compiler, optimized,
                         oracle=True, width=500, height=500, numeric=True)


if __name__ == "__main__":
    main()
