# Copyright (c) 2026 bhgv
"""Verify AS3 source stops on a real paired player using Unix and TCP.
Проверить остановки AS3 на парном плеере через Unix и TCP.
"""

import argparse
from pathlib import Path
from shutil import copy2
import subprocess
from tempfile import TemporaryDirectory

from check_as3_desktop import ENTRY, LIBRARY, ROOT, paired_exchange

MARKER = "PASS attached SWF 9 catalog, constructor point and linked source step with frame locals"


# EN: Compile a target and observe it through the production Dis debugger.
# RU: Собрать цель и проверить её через штатный отладчик Dis.
def scenario(args, root, module, mode, tcp):
    work = root / mode[2:]
    (work / "project").mkdir(parents=True)
    (work / "Project.as3").write_text(ENTRY, encoding="utf-8")
    (work / "project/price.as3").write_text(LIBRARY, encoding="utf-8")
    for name in ("idedebug.dis", "idefileops.dis"):
        copy2(args.runtime / name, work / name)
    copy2(module, work / module.name)
    runtime = args.runtime / "disvm"
    subprocess.run([runtime, "--native-spawn", mode, module.name],
                   cwd=work, check=True, timeout=15)
    paired_exchange(work,
                    lambda connection: [args.player, *connection, mode, "--symbols", "Project.sources"],
                    lambda connection: [runtime, *connection, "--at", "/rpc", "--",
                                        "--native-spawn", mode, module.name],
                    MARKER, tcp=tcp, timeout=15)
    print(f"PASS {mode}: {('TCP' if tcp else 'Unix')} attached AS3", flush=True)


# EN: Run the same paired source scenario in both dispatch modes.
# RU: Выполнить один сценарий парной отладки в обоих режимах исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "limbo", "player"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="as3-attached-") as directory:
        root = Path(directory)
        module = root / "attached-as3.dis"
        subprocess.run([args.limbo, "-I", ROOT / "disVM/upstream/module",
                        "-I", ROOT / "disVM/module", "-I", ROOT / "ide/dis/bridge",
                        "-o", module, ROOT / "ide/dis/tests/attached_as3.b"],
                       check=True, timeout=20)
        for mode, tcp in (("--no-jit", False), ("--jit", True)):
            scenario(args, root, module, mode, tcp)


if __name__ == "__main__":
    main()
