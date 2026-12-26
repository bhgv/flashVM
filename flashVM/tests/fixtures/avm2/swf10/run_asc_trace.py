#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile independent ASC movies with Ruffle's source-built imports and compare FlashVM traces.
Собрать независимые ролики ASC с импортами из исходников Ruffle и сравнить трассы FlashVM.
"""
import argparse
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory


# EN: tools/asc/asc.jar at Ruffle 02ba23c03a2c777d05ccc74af0cd5d733a23aebd.
# RU: tools/asc/asc.jar из ревизии Ruffle 02ba23c03a2c777d05ccc74af0cd5d733a23aebd.
ASC_SHA256 = "4dc2aef13198cfa0692b2f2dda3cce10890277066d7c5aa2ac3e9c9f9a2c462e"


def tag(code, payload=b""):
    """Build a short or long SWF tag. / Собрать короткий или длинный тег SWF."""
    size = len(payload)
    header = struct.pack("<H", (code << 6) | min(size, 63))
    if size >= 63:
        header += struct.pack("<I", size)
    return header + payload


def movie(abc, document, version, width=320, height=240):
    """Wrap ABC in one SWF frame. A missing document runs top-level statements eagerly.
    Упаковать ABC в кадр SWF. Без класса документа выполнить скрипт сразу.
    """
    # EN: Encode a positive authored rectangle in signed twips without assuming
    # a fixed bit width. Default dimensions preserve the existing fixtures.
    # RU: Кодировать положительный размер кадра знаковыми твипами без
    # фиксированной ширины поля. Значения по умолчанию сохраняют прежние тесты.
    if width <= 0 or height <= 0:
        raise ValueError("Invalid SWF frame extent")
    xmax, ymax = width * 20, height * 20
    bits = max(xmax, ymax).bit_length() + 1
    if bits > 31:
        raise ValueError("SWF RECT extent does not fit")
    rectangle_value = bits
    for coordinate in (0, xmax, 0, ymax):
        rectangle_value = (rectangle_value << bits) | coordinate
    count = 5 + 4 * bits
    padding = (-count) % 8
    rectangle = (rectangle_value << padding).to_bytes((count + padding) // 8, "big")
    body = b"".join((
        rectangle, struct.pack("<HH", 12 << 8, 1),
        tag(69, struct.pack("<I", 8)),  # FileAttributes, ActionScript 3
        tag(82, struct.pack("<I", int(bool(document))) + b"\0" + abc),  # DoABC
        tag(76, struct.pack("<HH", 1, 0) + document.encode("utf-8") + b"\0") if document else b"",  # SymbolClass
        tag(1), tag(0),  # ShowFrame, End
    ))
    return struct.pack("<3sBI", b"FWS", version, 8 + len(body)) + body


def build_imports(ruffle, directory):
    """Build ASC's compile-time declarations once. Never load these definitions into FlashVM.
    Собрать объявления для ASC один раз. В FlashVM эти определения не загружаются.
    """
    jar = ruffle / "tools/asc/asc.jar"
    if hashlib.sha256(jar.read_bytes()).hexdigest() != ASC_SHA256:
        raise ValueError(f"Unexpected ASC compiler at {jar}")
    globals_dir = ruffle / "core/src/avm2/globals"
    subprocess.run([
        "java", "-cp", jar, "macromedia.asc.embedding.ScriptCompiler",
        "-optimize", "-builtin", "-apiversioning", "-outdir", directory, "-out", "playerglobal",
        globals_dir / "Toplevel.as", globals_dir / "globals.as",
    ], cwd=directory, check=True, timeout=90)
    imports = directory / "playerglobal.abc"
    if not imports.stat().st_size:
        raise ValueError("Empty ASC import library")
    return jar, imports


def check_source(source, runner, version, compiler, optimized, oracle=False, eager=False,
                 width=320, height=240, numeric=False, expect_unsupported=False):
    """Compile source in isolation. Compare local or external reference lines in both engines.
    Собрать source отдельно и сравнить с локальной или внешней трассой в обоих движках.
    """
    jar, imports = compiler
    trace = source.with_name("output.txt") if oracle else source.with_suffix(".trace.txt")
    if not trace.is_file():
        raise FileNotFoundError(trace)
    print(f"{source.parent.name}/{source.name} SWF {version} optimize={optimized}", flush=True)
    with TemporaryDirectory(prefix="flashvm-asc-case-") as folder:
        local = Path(folder) / source.name
        shutil.copyfile(source, local)
        command = ["java", "-cp", jar, "macromedia.asc.embedding.Main", "-AS3", "-md", "-import", imports]
        if optimized:
            command.append("-optimize")
        subprocess.run(command + [local.name], cwd=folder, check=True, timeout=45)
        abc = local.with_suffix(".abc").read_bytes()
        if not abc:
            raise ValueError(f"Empty ABC for {source}")
        swf = local.with_suffix(".swf")
        swf.write_bytes(movie(abc, None if eager else source.stem, version, width, height))
        mode = "--unsupported-reference" if expect_unsupported else "--numeric-reference" if numeric else "--reference"
        subprocess.run([runner, mode, swf, trace, "1"], cwd=folder, check=True, timeout=45)


def main():
    """Run each supplied movie independently. / Выполнить каждый переданный ролик отдельно."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ruffle", type=Path, required=True, help="Pinned Ruffle source checkout")
    parser.add_argument("--runner", type=Path, required=True, help="flashvm_tests_avm2_timeline executable")
    parser.add_argument("--swf-version", type=int, default=10)
    parser.add_argument("--optimized", choices=("true", "false", "both"), default="both")
    parser.add_argument("--expect-unsupported", action="store_true", help="Assert rejection using a runner supporting --unsupported-reference")
    parser.add_argument("--vector-oracles", action="store_true", help="Include the four pinned Ruffle Vector cases")
    parser.add_argument("sources", type=Path, nargs="+", help="Standalone document classes with matching .trace.txt")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flashvm-asc-imports-") as folder:
        compiler = build_imports(args.ruffle.resolve(), Path(folder))
        cases = [(source.resolve(), False, False) for source in args.sources]
        if args.vector_oracles:
            tests = args.ruffle.resolve() / "tests/tests/swfs/avm2"
            for name in ("vector_enumeration", "vector_int_access", "vector_int_delete", "array_vector_null_callback"):
                cases.append((tests / name / "Test.as", True, name != "array_vector_null_callback"))
        for source, oracle, eager in cases:
            for optimized in (False, True):
                if args.optimized == "both" or args.optimized == str(optimized).lower():
                    check_source(source, args.runner.resolve(), args.swf_version, compiler, optimized, oracle, eager,
                                 expect_unsupported=args.expect_unsupported)


if __name__ == "__main__":
    main()
