# Copyright (c) 2026 bhgv
"""Verify script errors from the IDE terminal. / Проверить ошибки из терминала IDE."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Source root / корень исходников.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange

RUNTIME_SOURCE = 'outer();\ncrash() {\n    raise "script stopped here";\n}\nouter() {\n    crash();\n}\n'
SYNTAX_SOURCE = '# Unicode 😀\nx := ;\n'


# EN: Run the real .bs compiler and terminal under the paired renderer in
# both modes. The observer insists on the exact selection before closing.
# RU: Запустить компилятор .bs и терминал с парным рендерером в обоих режимах.
# Наблюдатель завершает IDE только после проверки точного выделения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    runtime = args.disvm.resolve()
    player_path = args.player.resolve()
    observers = tuple(Path(__file__).with_name(f"paired-script{suffix}.as").resolve()
                      for suffix in ("-check", ""))
    with TemporaryDirectory(prefix="paired-limbo-script-") as directory:
        root = Path(directory)
        package = root / "assets"
        package.mkdir()
        for module in runtime.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(runtime / "shell", package / "shell")
        copytree(ROOT / "ide/assets/fonts", package / "fonts")
        build_movie(package / "desktop-view.swf", args.as2.resolve(),
                    args.fir.resolve(), args.swl.resolve(), observers, fps=1)
        for mode in ("--jit", "--no-jit"):
            for kind, name, code in (("runtime", "failure.bs", RUNTIME_SOURCE),
                                     ("syntax", "syntax.bs", SYNTAX_SOURCE),
                                     ("edit", "src/main file.as2", 'var message = "Hello";\n')):
                workspace = root / (mode[2:] + "-" + kind)
                workspace.mkdir()
                document = kind + "-example.b"
                (workspace / name).parent.mkdir(exist_ok=True)
                (workspace / name).write_text(code, encoding="utf-8")
                (workspace / document).write_text("implement M;\nM: module {init:fn();};\ninit() {}\n")

                # EN/RU: Real mounted desktop / штатная парная IDE.
                def desktop(connection):
                    return (runtime / "disvm", *connection, "--at", "/rpc", "--assets", package,
                            "--document", "/" + document, "--", "--native-spawn", mode,
                            package / "desktop-paired.dis")

                # EN/RU: Actual FlashVM program / штатная программа FlashVM.
                def player(connection):
                    return (player_path, *connection, mode)

                paired_exchange(workspace, player, desktop,
                                "PASS MovieClip desktop: independent panes and acknowledged shutdown", timeout=35)
                if list(workspace.glob("*.dis")) or (workspace / name).read_bytes() != code.encode():
                    raise RuntimeError(f"{mode} {kind}: altered the script workspace")
                if kind == "edit":
                    print(f"PASS {mode}: Inferno edit opened a quoted relative .as2 path with AS syntax")
                else:
                    print(f"PASS {mode}: {kind} .bs fault opened the source with its selected span and message")


if __name__ == "__main__":
    main()
