#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile the two numeric first-step AS exercises for VM-only installations.
Скомпилировать два числовых упражнения AS для установки только VM.
The full FIR/compiler/linker pipeline remains in build.sh.
Полный маршрут FIR/компилятор/линкер остаётся в build.sh.
"""
import argparse
import ast
from pathlib import Path
import re
import struct
import sys

# EN/RU: AVM1 arithmetic opcodes / коды арифметики AVM1.
OPERATORS = {ast.Add: 0x0A, ast.Sub: 0x0B, ast.Mult: 0x0C, ast.Div: 0x0D}


def actions(node):
    """Emit only numeric literals and four binary operators, reject other syntax.
    Выдать только числа и четыре бинарных операции, отклонить прочий синтаксис.
    """
    if isinstance(node, ast.Constant):
        value = node.value
    elif sys.version_info < (3, 8) and isinstance(node, ast.Num):
        # EN/RU: Python 3.7 uses Num for numeric literals / Python 3.7 выдаёт Num для чисел.
        value = node.n
    else:
        value = None
    if type(value) is int:
        return b"\x96\x05\x00\x07" + struct.pack("<i", value)
    if isinstance(node, ast.BinOp) and type(node.op) in OPERATORS:
        return actions(node.left) + actions(node.right) + bytes([OPERATORS[type(node.op)]])
    raise ValueError(f"Unsupported first-step expression: {ast.dump(node)}")


def compile_demo(source):
    """Compile one trace statement into a one-frame SWF8.
    Скомпилировать один оператор trace в однофреймовый SWF8.
    """
    source = re.sub(r"//[^\n]*", "", source)
    match = re.fullmatch(r"\s*trace\((.*)\);\s*", source, re.S)
    if not match:
        raise ValueError("Expected one numeric trace statement")
    code = actions(ast.parse(match[1], mode="eval").body) + b"\x26\x00"
    # EN/RU: RECT in twips; 12 fps, one frame / RECT в твипах, 12 кадров/с, один кадр.
    bits = 14
    rectangle = bits
    for value in (0, 320 * 20, 0, 240 * 20):
        rectangle = (rectangle << bits) | value
    shift = (-(5 + bits * 4)) % 8
    body = (rectangle << shift).to_bytes((5 + bits * 4 + shift) // 8, "big")
    body += struct.pack("<HH", 12 << 8, 1)
    body += struct.pack("<H", (12 << 6) | len(code)) + code
    body += b"\x40\x00\x00\x00"
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def main():
    """Generate the two specified source files. / Собрать два указанных исходника."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    for name in ("constant", "arithmetic"):
        source = Path(__file__).with_name(name + ".as").read_text(encoding="utf-8")
        (args.output / (name + ".swf")).write_bytes(compile_demo(source))


if __name__ == "__main__":
    main()
