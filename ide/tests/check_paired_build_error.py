# Copyright (c) 2026 bhgv
"""Verify editor navigation on a failed build. / Проверить переход к ошибке сборки."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Source root / корень исходников.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange


# EN: Each error is on line 18, beyond the initial text viewport. Return
# a document path and fixture files relative to the test workspace.
# RU: Каждая ошибка на строке 18 за начальной областью редактора. Вернуть
# путь документа и файлы относительно рабочей области проверки.
def fixtures():
    context = "# Привет 😀\n# context\n"
    module = "implement Demo;\nDemo: module { init: fn(); };\n"
    yield "limbo", "source.b", {"source.b": module + "# pad\n" * 13 + context + "init() { a := ; }\n"}
    yield "as2", "source.as2", {"source.as2": "// pad\n" * 15 + context.replace("#", "//") + "var broken=;\n"}
    yield "include-syntax", "entry.b", {
        "entry.b": module + 'include "nested/broken.m";\ninit() {}\n',
        "nested/broken.m": "# pad\n" * 15 + context + "Broken: con ;\n",
    }
    yield "include-semantic", "entry.b", {
        "entry.b": module + 'include "semantic.m";\ninit() {}\n',
        "semantic.m": "Other: module {\n" + "# pad\n" * 14 + context + "    Value: con missing_identifier;\n};\n",
    }


# EN: Compile the real view plus the test observer, then run each fixture
# through installed DisVM and FlashVM in interpreter and JIT modes.
# RU: Собрать штатный SWF с наблюдателем и прогнать сценарии на DisVM и
# FlashVM в режимах интерпретатора и JIT.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    runtime = args.disvm.resolve()
    player_path = args.player.resolve()
    observers = tuple(Path(__file__).with_name(f"paired-build-error{suffix}.as").resolve()
                      for suffix in ("-location", ""))
    with TemporaryDirectory(prefix="paired-build-error-") as directory:
        root = Path(directory)
        package = root / "assets"
        package.mkdir()
        for module in runtime.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(ROOT / "ide/assets/fonts", package / "fonts")
        build_movie(package / "desktop-view.swf", args.as2.resolve(),
                    args.fir.resolve(), args.swl.resolve(), observers, fps=60)
        for mode in ("--no-jit", "--jit"):
            for name, document, inputs in fixtures():
                workspace = root / (mode[2:] + "-" + name)
                workspace.mkdir()
                for path, code in inputs.items():
                    target = workspace / path
                    target.parent.mkdir(parents=True, exist_ok=True)
                    target.write_text(code, encoding="utf-8")

                # EN/RU: Delegate only the connected descriptor. / Передать подключённый дескриптор.
                def desktop(connection):
                    return (runtime / "disvm", *connection, "--at", "/rpc", "--assets", package,
                            "--document", "/" + document, "--", "--native-spawn", mode,
                            package / "desktop-paired.dis")

                # EN/RU: Use the ordinary renderer. / Запустить обычный рендерер.
                def player(connection):
                    return (player_path, *connection, mode, "--window")

                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                                ("PASS diagnostic balloon moved, dismissed, and left the source viewport intact",), timeout=30)
                for path, code in inputs.items():
                    if (workspace / path).read_bytes() != code.encode():
                        raise RuntimeError(f"{mode} {name}: build changed {path}")
                print(f"PASS {mode} {name}: diagnostic balloon, pointer, Escape, F8 and typing", flush=True)


if __name__ == "__main__":
    main()
