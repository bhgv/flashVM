# Copyright (c) 2026 bhgv
"""Native editable help workflow / Проверка редактируемых примеров в IDE."""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory
from check_paired_desktop import build_movie, paired_exchange


# EN/RU: Run the production desktop plus a test observer, in both execution modes.
# Запустить штатную IDE с наблюдателем в обоих режимах выполнения.
def check(out, build, only=None):
    with TemporaryDirectory(prefix="help-editable-") as directory:
        work = Path(directory)
        package = work / "package"
        package.mkdir()
        assets = out / "desktop-ide"
        for module in assets.glob("*.dis"):
            copy2(module, package / module.name)
        for folder in ("fonts", "help"):
            copytree(assets / folder, package / folder)
        probe = Path(__file__).with_name("paired-help-editable.as")
        build_movie(package / "desktop-view.swf", build / "as2/view/as2_viewc",
                    build / "fir", build / "linker/swl", (probe,))
        # EN/RU: Independent clean desktop for each source and launch intent.
        # Отдельная чистая IDE для каждого исходника и способа запуска.
        def exercise(case):
            mode, index, language, intent = case
            folder = work / f"{mode[2:]}-{index}-{intent}"
            folder.mkdir()
            name = f"sample{index}-{intent}.as2"
            (folder / name).write_text("trace(42);\n", encoding="ascii")

            # EN/RU: Real player with isolated video/audio drivers / штатный плеер.
            def player(connection):
                return ("env", "SDL_VIDEODRIVER=dummy", "SDL_AUDIODRIVER=dummy",
                        "FVM_IDE_LANGUAGE=ru", out / "flashvm/flashvm_styx_player",
                        *connection, mode, "--window")

            # EN/RU: Stock paired Dis application and mounted help / штатная IDE.
            def desktop(connection):
                return (out / "disvm-runtime/disvm", *connection, "--at", "/rpc",
                        "--document", "/" + name, "--", "--native-spawn",
                        mode, package / "desktop-paired.dis")

            expected = (f"PASS help editor HELP {language} RUN",
                        f"PASS help compile HELP {language} RUN",
                        f"PASS help {intent} HELP {language} RUN")
            paired_exchange(folder, player, desktop, "PASS MovieClip desktop", expected, timeout=120)
            print(mode, language, intent, "PASS", flush=True)

        cases = [(mode, index, language, intent)
                 for mode in ("--no-jit", "--jit")
                 for index, language in enumerate(("AS1", "AS2", "AS3", "LIMBO"))
                 for intent in ("run", "debug")]
        if only:
            cases = [case for case in cases if case[2] == only]
        with ThreadPoolExecutor(max_workers=4) as executor:
            list(executor.map(exercise, cases))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda p: Path(p).resolve())
    parser.add_argument("build", type=lambda p: Path(p).resolve())
    parser.add_argument("--only", choices=("AS1", "AS2", "AS3", "LIMBO"))
    args = parser.parse_args()
    check(args.out, args.build, args.only)
