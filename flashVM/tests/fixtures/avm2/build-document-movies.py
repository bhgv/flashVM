#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Build original independent Flex document-class test movies.
Собрать исходные независимые тестовые фильмы классов документа через Flex.
"""
import argparse
from pathlib import Path
import subprocess

# EN/RU: The unoptimized versions test separate DoABC tags.
# Неоптимизированные варианты проверяют отдельные теги DoABC.
CASES = (
    ("Main", "Main", True, False),
    ("Fails", "Fails", True, True),
    ("DomainMain", "DomainMain", True, False),
    ("DomainSeparate", "DomainMain", False, False),
    ("SymbolMovie", "SymbolMovie", True, False),
    ("SymbolMovieSeparate", "SymbolMovie", False, False),
    ("LoadMain", "LoadMain", True, False),
    ("LoadChild", "LoadChild", True, False),
    ("InheritedMovie", "InheritedMovie", True, False),
    ("InheritedSeparate", "InheritedMovie", False, False),
    ("InterfaceMovie", "InterfaceMovie", True, False),
    ("InterfaceSeparate", "InterfaceMovie", False, False),
    ("ExceptionsMovie", "ExceptionsMovie", True, False),
    ("ExceptionsSeparate", "ExceptionsMovie", False, False),
)


def main():
    """Compile the full catalogue into output; fail on compiler errors.
    Собрать весь каталог в output; при ошибке компилятора завершиться с ошибкой.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mxmlc", required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    source = Path(__file__).resolve().parent
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    for name, document, optimize, compress in CASES:
        subprocess.run([args.mxmlc, "-compiler.source-path=.", "-target-player=9.0.0",
                        "-swf-version=9", "-compiler.debug=false",
                        "-compiler.omit-trace-statements=false",
                        "-compiler.optimize=" + str(optimize).lower(),
                        "-compiler.compress=" + str(compress).lower(),
                        "-static-link-runtime-shared-libraries=true",
                        "-output=" + str(output / (name + ".swf")),
                        "demo/" + document + ".as"], cwd=source, check=True)


if __name__ == "__main__":
    main()
