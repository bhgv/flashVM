# Copyright (c) 2027 bhgv
"""Verify IDE byte blocks against Python with an optional portable runtime.
Сверить байтовые блоки IDE с Python, включая запуск без нативного модуля.
"""
import argparse
import base64
from pathlib import Path
import shutil
import subprocess
from tempfile import TemporaryDirectory


# EN: Build a test guest with the matching compiler, generate binary samples
# only in the temporary directory and run both execution modes.
# RU: Собрать гостевой тест комплектным компилятором, создать образцы только
# во временном каталоге и проверить оба режима исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--disvm", type=Path, required=True)
    parser.add_argument("--limbo", type=Path, required=True)
    parser.add_argument("--modules", type=Path, required=True)
    parser.add_argument("--portable", action="store_true", help="expect a runtime without $Filebytes")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    with TemporaryDirectory(prefix="viewer-bytes-") as tmp:
        base = Path(tmp)
        data = bytes(range(256)) * 12 + b"\x00\xff"
        (base / "input.bin").write_bytes(data)
        for size in (1, 2, 3, 1535, 1536, 1537, 1538, 3071, 3072, 3073, 3074):
            (base / f"answer-{size}").write_bytes(base64.b64encode(data[:size]))
        (base / "valid.txt").write_bytes(b"x" * 1535 + "Я".encode() + b"y" * 1535)
        (base / "bad.txt").write_bytes(b"x" * 1535 + b"\xd0\xff" + b"y" * 1535)
        shutil.copyfile(args.modules / "idefileops.dis", base / "idefileops.dis")
        module = base / "viewer-bytes.dis"
        subprocess.run([args.limbo.resolve(), "-I", root / "disVM/upstream/module",
                        "-I", root / "disVM/module", "-I", root / "ide/dis/bridge",
                        "-I", root / "ide/dis/app", "-o", module,
                        root / "ide/dis/tests/viewer-bytes.b"], check=True)
        for mode in ("--no-jit", "--jit"):
            command = [args.disvm.resolve(), "--native-spawn", mode, module]
            route = "portable Limbo loop" if args.portable else "native Filebytes"
            result = subprocess.run(command, cwd=base, stdout=subprocess.PIPE,
                                    stderr=subprocess.STDOUT, text=True, timeout=90)
            if (result.returncode or route not in result.stdout or
                    "PASS file blocks, Base64 and UTF-8" not in result.stdout):
                raise RuntimeError(result.stdout)
            print(mode, result.stdout.strip(), flush=True)


if __name__ == "__main__":
    main()
