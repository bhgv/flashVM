# Copyright (c) 2026 bhgv
"""Check desktop brush admission and SVG persistence in a private Dis session.
Проверить допуск мазков и сохранение SVG в отдельном сеансе Dis.
"""

import argparse
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree


# EN: Compile a private desktop entry point with the matching Limbo SDK.
# Run it against the supplied runtime and modules, with separate SVGs per mode.
# RU: Собрать отдельную точку входа рабочего стола штатным SDK Limbo.
# Запустить её с указанными DisVM и модулями, выделяя SVG для каждого режима.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--limbo", type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--modules", type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--mode", choices=("jit", "no-jit"), action="append")
    args = parser.parse_args()
    tests = Path(__file__).resolve().parent
    root = tests.parents[1]
    app = root / "ide/dis/app"
    entry = (app / "desktop.b").read_text(encoding="utf-8")
    start = "    run(0);"
    if entry.count(start) != 1:
        raise RuntimeError("Cannot locate the unpaired desktop entry point")
    includes = (root / "disVM/upstream/module", root / "ide/dis", root / "ide/dis/bridge",
                root / "ide/syntax", root / "ide/dis/examples/workspace", root / "disVM/module",
                root / "disVM/broker", app, tests)
    with TemporaryDirectory(prefix="brush-admission-") as directory:
        work = Path(directory)
        source = work / "desktop.b"
        source.write_text(entry.replace(start, "    checkbrushadmission();") +
                          '\ninclude "brush-admission.b";\n', encoding="utf-8")
        model = work / "brush-admission.dis"
        subprocess.run((args.limbo, *("-I" + str(path) for path in includes), "-o", model, source),
                       check=True, timeout=60)
        modules = sorted(args.modules.glob("*.dis"))
        if not modules:
            raise RuntimeError(f"No Dis modules in {args.modules}")
        for mode in args.mode or ("no-jit", "jit"):
            session = work / mode
            session.mkdir()
            for module in modules:
                shutil.copyfile(module, session / module.name)
            entrypoint = session / model.name
            shutil.copyfile(model, entrypoint)
            result = subprocess.run((args.disvm, "--native-spawn", f"--{mode}", entrypoint),
                                    cwd=session, timeout=45, capture_output=True, text=True)
            print(result.stdout, end="", flush=True)
            if result.returncode:
                raise RuntimeError(f"{mode}: {result.stderr or 'no brush admission result'}")
            for marker in ("h", "j"):
                if f"PASS desktop brush admission and saved SVG {marker}" not in result.stdout.splitlines():
                    raise RuntimeError(f"{mode}: no {marker} brush admission result")
                paths = ElementTree.parse(session / f"Brush-{marker}.svg").findall(".//{*}path")
                if len(paths) != 1 or paths[0].get("fill") != "#245ac4":
                    raise RuntimeError(f"{mode}: expected exactly one saved blue {marker} brush from the retry")
            print(f"PASS --{mode}", flush=True)


if __name__ == "__main__":
    main()
