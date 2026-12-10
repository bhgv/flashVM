# Copyright (c) 2026 bhgv
"""Check paired editor code tools. / Проверить инструменты кода на штатной паре VM."""

import argparse
import os
import subprocess
import sys
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
from unittest.mock import patch

from check_paired_desktop import build_movie, paired_exchange

ROOT = Path(__file__).resolve().parents[2]  # Repository assets / ресурсы репозитория.
CASES = {"b": "limbo", "bs": "limbo", "as": "as2", "as1": "as1", "as2": "as2", "as3": "as3"}


# EN: Install compiled observers and production Dis modules in a fixture package.
# RU: Уложить скомпилированных наблюдателей и штатные модули Dis в тестовый пакет.
def build_package(args, package, *observers):
    package.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, package / module.name)
    copytree(ROOT / "ide/assets/fonts", package / "fonts")
    subprocess.run(
        (sys.executable, ROOT / "ide/build_desktop_help.py", package / "help",
         "--install", args.disvm / "help-volumes"), check=True, timeout=30
    )
    scripts = tuple(Path(__file__).with_name(name) for name in observers)
    build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, scripts)


# EN: Open one real document with a neighboring include and run the paired observer.
# RU: Открыть настоящий документ с соседним включением и запустить наблюдатель пары.
def verify(args, package, workspace, extension, language, mode):
    folder = workspace / "code"
    folder.mkdir(parents=True)
    document = folder / f"input.{extension}"
    if language == "limbo":
        include = folder / "declarations.m"
        fixtures = "".join(f"support{i}: con {i};\n" for i in range(12))
        include.write_text("support: con 1;\n" + fixtures, encoding="ascii")
        source = 'include "declarations.m";\ncodeTask(): int {\n    return sup;\n}\n'
    else:
        include = folder / "declarations.as"
        fixtures = "".join(f"function support{i}() {{ return {i}; }}\n" for i in range(12))
        include.write_text("function support() { return 1; }\n" + fixtures, encoding="ascii")
        source = 'include "declarations.as";\nfunction codeTask() {\n    return sup;\n}\n'
    document.write_text(source, encoding="ascii")

    # EN/RU: Production player on the inherited Styx channel / штатный плеер на переданном канале Styx.
    def player(connection):
        return (args.player, *connection, mode, "--window")

    # EN/RU: Production paired application / штатное приложение пары.
    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc",
                "--document", f"/code/{document.name}", "--", "--native-spawn", mode,
                package / "desktop-paired.dis")

    paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", timeout=25)
    proof = (workspace / "code-proof.txt").read_text(encoding="ascii")
    builtin = "Sys" if language == "limbo" else "Array"
    expected = source.replace("return sup;", f"return support{builtin};")
    if proof != f"PASS {language}" or document.read_text(encoding="ascii") != expected:
        raise RuntimeError(f"{extension} {mode}: {proof!r}")
    print(f"PASS {extension} {mode}: tags, scrollable completion, VFS include, library help and insertion", flush=True)


# EN: Exercise an unnamed draft using the installed SDK or a workspace override.
# RU: Проверить неназванный черновик со встроенным SDK или локальной подменой.
def verify_limbo_includes(args, package, workspace, mode, override):
    workspace.mkdir()
    (workspace / "local.m").write_text("#" + "x" * 2200 + "\nLocalTail: con 1;\n", encoding="ascii")
    if override:
        (workspace / "sys.m").write_text("ProjectSys: con 2;\n", encoding="ascii")
    reports = workspace.parent / (workspace.name + "-reports")
    reports.mkdir()

    # EN/RU: No saved document is selected. / Сохранённый документ не выбран.
    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", package,
                "--", "--native-spawn", mode, package / "desktop-paired.dis")

    # EN/RU: Drive the real editor through its queues. / Управлять штатным редактором через его очереди.
    def player(connection):
        return (args.player, *connection, mode, "--window")

    source = "the workspace" if override else "the embedded SDK"
    marker = f"PASS unsaved Limbo include from {source}"
    with patch.dict(os.environ, {"FVM_IDE_CRASH_DIR": str(reports)}):
        paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", (marker,), timeout=25)
    if any(reports.glob("*.txt")) or any(path.suffix in (".b", ".dis", ".sbl") for path in workspace.iterdir()):
        raise RuntimeError(f"{mode} {source}: a crash report or a saved draft appeared")
    print(f"{mode} {marker}", flush=True)


# EN: Check every requested suffix in both modes with no mocked compiler or desktop.
# RU: Проверить каждый требуемый суффикс в обоих режимах без подмены компилятора или IDE.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-code-tools-") as temporary:
        root = Path(temporary)
        includes = root / "includes"
        build_package(args, includes, "paired-limbo-includes.as")
        for mode in ("--no-jit", "--jit"):
            for override in (False, True):
                verify_limbo_includes(args, includes, root / f"{mode[2:]}-includes-{override}", mode, override)
        package = root / "package"
        build_package(args, package, "paired-code-tools.as", "paired-code-tools-library.as")
        for extension, language in CASES.items():
            for mode in ("--no-jit", "--jit"):
                verify(args, package, root / f"{extension}-{mode[2:]}", extension, language, mode)


if __name__ == "__main__":
    main()
