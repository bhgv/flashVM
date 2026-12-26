#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify the numeric part of the pinned external displayobject_z trace.
Проверить числовую часть закреплённого внешнего эталона displayobject_z.

The external image and Stage scale setup is deliberately not run; the original program is a
separate integration test. The complete reference text is not shortened.
Внешняя настройка изображения и масштаба Stage намеренно не выполняется; исходный ролик
является отдельным интеграционным тестом. Эталонный текст не сокращается.
"""

import argparse
from pathlib import Path
import shutil
from tempfile import TemporaryDirectory

from run_asc_trace import build_imports, check_source


def numeric_source(path, movieclip_wrapper):
    """Extract the original numeric method without changing its code.
    Выделить исходный числовой метод, не изменяя его код.
    """
    source = path.read_text(encoding="utf-8")
    call = "            testImageComparison();\n"
    image_method = "        private function testImageComparison() : void {"
    stage_setup = "            stage.scaleMode = StageScaleMode.NO_SCALE;\n"
    wrapper = "public class Test extends Sprite {"
    if (source.count(call) != 1 or source.count(image_method) != 1
            or source.count(wrapper) != 1 or source.count(stage_setup) != 1):
        raise ValueError("Unexpected pinned displayobject_z fixture")
    # EN: The image method is last in the pinned class. Keep both blank traces.
    # RU: Графический метод последний в закреплённом классе. Сохранить оба пустых trace.
    # EN: The scale policy belongs to the visual setup, not the numeric method.
    # RU: Политика масштаба относится к настройке вывода, не к числовому методу.
    numeric = source[:source.index(image_method)].replace(call, "").replace(stage_setup, "")
    numeric += "    }\n}\n"
    if movieclip_wrapper:
        # EN: Only the document wrapper changes; the object under test remains Sprite.
        # RU: Меняется лишь оболочка документа; проверяемый объект остаётся Sprite.
        numeric = numeric.replace(wrapper, "public class Test extends MovieClip {")
    return numeric


def main():
    """Compile both ASC modes and compare the entire external text in both engines.
    Собрать обе настройки ASC и сверить весь внешний текст в обоих движках.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--movieclip-wrapper", action="store_true",
                        help="Adapt only the external document class wrapper")
    args = parser.parse_args()
    ruffle = args.ruffle.resolve()
    runner = args.runner.resolve()
    external = ruffle / "tests/tests/swfs/avm2/displayobject_z"
    print("displayobject_z numeric only; "
          + ("MovieClip document wrapper" if args.movieclip_wrapper
             else "original Sprite document wrapper"), flush=True)
    with TemporaryDirectory(prefix="flashvm-z-oracle-") as directory:
        root = Path(directory)
        imports = root / "imports"
        imports.mkdir()
        case = root / "displayobject_z_numeric"
        case.mkdir()
        source = case / "Test.as"
        source.write_text(numeric_source(external / "Test.as", args.movieclip_wrapper),
                          encoding="utf-8")
        shutil.copyfile(external / "output.txt", case / "Test.trace.txt")
        compiler = build_imports(ruffle, imports)
        for optimized in (False, True):
            check_source(source, runner, 10, compiler, optimized)


if __name__ == "__main__":
    main()
