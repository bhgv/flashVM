# Copyright (c) 2026 bhgv
# EN: Check the real Dis IDE build worker and its exact AS3 source index.
# RU: Проверить штатный worker сборки Dis IDE и точный индекс исходников AS3.
from pathlib import Path
import os
import shutil
import subprocess
import sys
import tempfile


# EN: Build borrowed fixtures in an owned temporary directory or the caller's
# empty output directory. Return only after verifying the exported images/map.
# RU: Собрать исходники во временном каталоге либо в пустом каталоге владельца.
# Завершиться после проверки экспортированных образов и карты.
def check(runtime, sources, mode, directory):
    names = ("Main.as3", "Quote.as3", "UnitPrice.as3")
    paths = ("/project/Main.as3", "/project/shop/Quote.as3", "/project/measures/UnitPrice.as3")
    for name in names:
        shutil.copyfile(sources / name, directory / name)
    manifest = directory / "Project-debug.sources"
    command = [str(runtime), "--native-spawn", mode, str(runtime.parent / "as3-project.dis")]
    result = subprocess.run(command, cwd=directory, text=True, capture_output=True, timeout=60,
                            env=dict(os.environ, TMPDIR=str(directory / "unavailable")))
    if result.returncode or "PASS native AS3 project worker" not in result.stdout:
        raise RuntimeError(result.stdout + result.stderr)
    expected = ["ABC1"] + [
        path.encode().hex() + " " + (sources / name).read_bytes().hex()
        for name, path in zip(names, paths)
    ]
    if manifest.read_text(encoding="ascii").splitlines() != expected:
        raise RuntimeError("native AS3 project lost source identity or bytes")
    for image in ("Project.swf", "Project-debug.swf"):
        if (directory / image).read_bytes()[:4] != b"CWS\x09":
            raise RuntimeError("native build did not emit a complete SWF 9")
    print(result.stdout.strip())


# EN: Accept paths to a built runtime and authored source files plus a dispatch mode.
# RU: Принять пути к runtime и исходникам и режим исполнения.
def main():
    runtime, sources = (Path(arg).resolve() for arg in sys.argv[1:3])
    mode = sys.argv[3]
    if len(sys.argv) == 5:
        directory = Path(sys.argv[4]).resolve()
        directory.mkdir()
        check(runtime, sources, mode, directory)
    else:
        with tempfile.TemporaryDirectory(prefix="native-as3-project-") as work:
            check(runtime, sources, mode, Path(work))


if __name__ == "__main__":
    main()
