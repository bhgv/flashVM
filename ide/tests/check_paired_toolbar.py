# Copyright (c) 2026 bhgv
"""Exercise toolbar actions and Inferno sh I/O. / Проверить тулбар и I/O Inferno sh."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # EN/RU: Repository root / корень проекта.
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
sys.path.insert(0, str(ROOT / "ide"))
from build_paired_view import build_movie
from run import paired_exchange


# EN: Test both VM modes with real compiled modules and a separate VFS workspace.
# RU: Проверить оба режима VM с настоящими модулями и отдельной рабочей областью VFS.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=Path, required=True)
    args = parser.parse_args()
    runtime = args.disvm.resolve()
    player_path = args.player.resolve()
    observers = tuple(Path(__file__).with_name(name).resolve() for name in
                      ("paired-toolbar-build.as", "paired-toolbar-shell.as",
                       "paired-scrollbars.as", "paired-toolbar.as"))
    with TemporaryDirectory(prefix="paired-toolbar-") as directory:
        root = Path(directory)
        package = root / "package"
        package.mkdir()
        for module in runtime.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(runtime / "shell", package / "shell")
        copytree(ROOT / "ide/assets/fonts", package / "fonts")
        build_movie(package / "desktop-view.swf", args.as2.resolve(),
                    args.fir.resolve(), args.swl.resolve(), observers, fps=1)
        for mode in ("--no-jit", "--jit"):
            workspace = root / mode[2:]
            workspace.mkdir()
            (workspace / "source.b").write_text(
                "implement Test;\nTest: module { init: fn(); };\ninit() {}\n", encoding="utf-8")

            # EN: Send source, shell I/O and UI across the production mounted path.
            # RU: Провести исходник, I/O shell и UI через штатный путь монтирования.
            def desktop(connection):
                return (runtime / "disvm", *connection, "--at", "/rpc", "--assets", package,
                        "--document", "/source.b", "--", "--native-spawn", mode, package / "desktop-paired.dis")

            # EN/RU: Run the actual renderer / Запустить штатный рендерер.
            def player(connection):
                return (player_path, *connection, mode)

            paired_exchange(workspace, player, desktop,
                            "PASS MovieClip desktop: independent panes and acknowledged shutdown", timeout=40)
            if not (workspace / "test/nested/deep").is_dir():
                raise RuntimeError(f"{mode}: shell mkdir did not create directories in the VFS workspace")
            received = (workspace / "received.txt").read_text(encoding="utf-8")
            if received != "проверка\n":
                raise RuntimeError(f"{mode}: terminal scrolling or foreground cat failed: {received!r}")
            print(f"PASS {mode}: terminal wheel, swipe, thumb and bottom follow; both SVG axes")
            print(f"PASS {mode}: Build, Error, Log, Debug and Inferno terminal with stdin, stdout, stderr and EOF")


if __name__ == "__main__":
    main()
