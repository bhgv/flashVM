# Copyright (c) 2026 bhgv
"""Native AS2 global help integration / Проверка глобальной справки AS2."""
import argparse
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
from check_paired_desktop import build_movie, paired_exchange


# EN/RU: Run the production desktop plus a test observer, in both execution modes.
# Запустить штатную IDE с наблюдателем в обоих режимах выполнения.
def check(out, build):
    with TemporaryDirectory(prefix="as2-global-help-") as directory:
        work = Path(directory)
        package = work / "package"
        package.mkdir()
        assets = out / "desktop-ide"
        for module in assets.glob("*.dis"):
            copy2(module, package / module.name)
        for folder in ("fonts", "help"):
            copytree(assets / folder, package / folder)
        probe = Path(__file__).with_name("paired-as2-global-help.as")
        build_movie(package / "desktop-view.swf", build / "as2/view/as2_viewc",
                    build / "fir", build / "linker/swl", (probe,))
        for mode in ("--no-jit", "--jit"):
            folder = work / mode[2:]
            folder.mkdir()
            (folder / "sample.as2").write_text("trace(42);\n", encoding="ascii")

            # EN/RU: Isolate the player's language and SDL environment.
            # Изолировать язык плеера и окружение SDL.
            def player(connection):
                return ("env", "SDL_VIDEODRIVER=dummy", "SDL_AUDIODRIVER=dummy",
                        "FVM_IDE_LANGUAGE=ru", out / "flashvm/flashvm_styx_player",
                        *connection, mode, "--window")

            # EN/RU: Use real paired Dis application and mounted help volumes.
            # Использовать штатное приложение Dis и смонтированные тома справки.
            def desktop(connection):
                return (out / "disvm-runtime/disvm", *connection, "--at", "/rpc",
                        "--document", "/sample.as2", "--", "--native-spawn",
                        mode, package / "desktop-paired.dis")

            expected = "PASS AS2 global help: EN PDF and RU FIR full-text UI search"
            paired_exchange(folder, player, desktop, "PASS MovieClip desktop", (expected,), timeout=120)
            print(mode, expected, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda p: Path(p).resolve())
    parser.add_argument("build", type=lambda p: Path(p).resolve())
    args = parser.parse_args()
    check(args.out, args.build)
