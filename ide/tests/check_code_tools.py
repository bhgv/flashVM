# Copyright (c) 2026 bhgv
"""Check paired editor code tools. / Проверить инструменты кода на штатной паре VM."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie, paired_exchange

ROOT = Path(__file__).resolve().parents[2]  # Repository assets / ресурсы репозитория.
CASES = {"b": "limbo", "bs": "limbo", "as": "as2", "as1": "as1", "as2": "as2", "as3": "as3"}


# EN: Install a single compiled observer and production Dis modules in the fixture package.
# RU: Уложить один скомпилированный наблюдатель и штатные модули Dis в тестовый пакет.
def build_package(args, package):
    package.mkdir()
    for module in args.disvm.glob("*.dis"):
        copy2(module, package / module.name)
    copytree(ROOT / "ide/assets/fonts", package / "fonts")
    copytree(args.disvm / "help", package / "help")
    observer = Path(__file__).with_name("paired-code-tools.as")
    library = observer.with_name("paired-code-tools-library.as")
    build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, (observer, library))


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
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", package,
                "--document", f"/code/{document.name}", "--", "--native-spawn", mode,
                package / "desktop-paired.dis")

    paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", timeout=25)
    proof = (workspace / "code-proof.txt").read_text(encoding="ascii")
    builtin = "Sys" if language == "limbo" else "Array"
    expected = source.replace("return sup;", f"return support{builtin};")
    if proof != f"PASS {language}" or document.read_text(encoding="ascii") != expected:
        raise RuntimeError(f"{extension} {mode}: {proof!r}")
    print(f"PASS {extension} {mode}: tags, scrollable completion, VFS include, library help and insertion", flush=True)


# EN: Check every requested suffix in both modes with no mocked compiler or desktop.
# RU: Проверить каждый требуемый суффикс в обоих режимах без подмены компилятора или IDE.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-code-tools-") as temporary:
        root = Path(temporary)
        package = root / "package"
        build_package(args, package)
        for extension, language in CASES.items():
            for mode in ("--no-jit", "--jit"):
                verify(args, package, root / f"{extension}-{mode[2:]}", extension, language, mode)


if __name__ == "__main__":
    main()
