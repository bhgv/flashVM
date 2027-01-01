# Copyright (c) 2027 bhgv
"""Compile movies for four-frame pixel and trace checks without a Flex SDK.
Собрать ролики для проверки пикселей и трасс четырёх кадров без Flex SDK.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from movie import build


def negative_cases(compiler, root):
    """Reject invalid bindings before replacing the output. / Проверить отказ до замены результата."""
    source = root / "Probe.as"
    output = root / "Probe.swf"
    previous = b"unchanged"
    output.write_bytes(previous)
    for statement, method, diagnostic in (
        ("misspelled = 1", "", "assignment before declaration"),
        ("misspelled()", "", "missing AS3 document member"),
        ("v = 2", "", "cannot assign AS3 const field"),
        ("getTimer(0)", "", "invalid AS3 native package function signature"),
        ("getQualifiedClassName()", "", "invalid AS3 native package function signature"),
        ("var n:getTimer = null", "", "missing AS3 class type"),
        ("var n:Object = new getTimer()", "", "missing AS3 class type"),
        ("trace(v)", "private static function bad():int { return state; }", "read before initialized"),
        ("if (true) {var a:Array = [1];} trace(a)", "", "read before initialized"),
    ):
        source.write_text(
            "package { import flash.display.MovieClip; import flash.utils.getTimer;"
            "import flash.utils.getQualifiedClassName; public class Probe extends MovieClip {"
            "private const v:int = 1; private var state:int; " + method +
            " public function Probe() {super(); " + statement + ";} } }", encoding="utf-8")
        result = subprocess.run([compiler.resolve(), "--swf-version", "9", output, source],
                                stderr=subprocess.PIPE)
        if result.returncode != 1 or diagnostic.encode() not in result.stderr or output.read_bytes() != previous:
            raise RuntimeError((statement, method, result.returncode, result.stderr))


def main():
    """Pass both optimized and plain movies. / Проверить обе формы сборки."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("fixtures", type=Path)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-bitmaps-") as directory:
        command = [args.runner.resolve()]
        for name in ("Bitmaps", "Filters"):
            if name == "Filters":
                command.append("--filters")
            source = args.fixtures / (name + "Movie.as")
            for version in (9, 43):
                for optimize in (False, True):
                    output = Path(directory) / f"{name}-{version}-{int(optimize)}.swf"
                    build(args.compiler, output, source, version, optimize)
                    command.append(output)
        subprocess.run(command, check=True)
        negative_cases(args.compiler, Path(directory))


if __name__ == "__main__":
    main()
