#!/usr/bin/env python3
# Copyright (c) 2027 bhgv
"""Check Vector calls and native class gates without implicit imports.
Проверить вызовы Vector и границы нативных классов без явных импортов.
"""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from run_trace import check


# EN: Compile a single isolated expression. RU: Скомпилировать одно изолированное выражение.
PROBE = """package {
    import flash.display.MovieClip;
    public class Probe extends MovieClip {
        public function Probe() {
            super();
            var value:Object = EXPRESSION;
        }
    }
}"""


def probe(compiler, work, expression, version, diagnostic=None):
    """Preserve prior output on error. / При ошибке сохранить предыдущий результат."""
    source = work / "Probe.as"
    movie = work / "Probe.swf"
    source.write_text(PROBE.replace("EXPRESSION", expression), encoding="utf-8")
    movie.write_bytes(b"untouched")
    result = subprocess.run([compiler, "--swf-version", str(version), movie, source],
                            stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if diagnostic is None:
        if result.returncode or movie.read_bytes()[:4] != b"FWS" + bytes([version]):
            raise ValueError((expression, result.stderr))
    elif (result.returncode != 1 or diagnostic not in result.stderr or
          movie.read_bytes() != b"untouched"):
        raise ValueError((expression, result.returncode, result.stderr))


def reference_budget(compiler, work):
    """Reuse a full type table and reject its first overflow. / Проверить повторы и переполнение таблицы."""
    groups = {
        "geom": "Point Rectangle Matrix ColorTransform Transform Matrix3D Vector3D PerspectiveProjection",
        "display": "Bitmap BitmapData Shape Sprite Loader GraphicsPath GraphicsTrianglePath GraphicsSolidFill",
        "net": "URLRequest URLLoader URLVariables Socket NetConnection NetStream",
        "text": "TextField TextFormat TextLineMetrics Font",
        "utils": "ByteArray Dictionary Timer",
        "system": "ApplicationDomain System",
    }
    names = ["flash." + package + "." + name for package, types in groups.items() for name in types.split()]
    # EN: 31 qualified names plus one implicit factory. RU: 31 полное имя и одна неявная фабрика.
    declarations = "".join("; var t{}:{} = null".format(i, name) for i, name in enumerate(names))
    full = "[Vector.<int>([]), Vector.<Number>([])]" + declarations
    probe(compiler, work, full, 10)
    probe(compiler, work, full + "; var extra:flash.media.Video = null", 10, b"class type count exceeds")


def main():
    """Verify both sides of SWF10. / Проверить обе стороны границы SWF10."""
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    check(args.source, args.runner, args.compiler, 10, False)
    with TemporaryDirectory(prefix="flashvm-vectors-") as directory:
        work = Path(directory)
        reference_budget(args.compiler, work)
        for expression in ("Vector.<int>([1])", "new Vector.<uint>(2)",
                           "new flash.geom.Matrix3D()", "new flash.geom.PerspectiveProjection()"):
            probe(args.compiler, work, expression, 9, b"requires profile 1000, target profile 900")
            probe(args.compiler, work, expression, 10)
        for expression in ("Vector.<Number>()", "Vector.<int>([], [])", "Vector.<int([])"):
            probe(args.compiler, work, expression, 10, b"syntax")
        probe(args.compiler, work, "Vector.<Absent>([])", 10, b"missing AS3 class type")


if __name__ == "__main__":
    main()
