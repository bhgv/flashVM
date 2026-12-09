# Copyright (c) 2026 bhgv
"""Verify Dis array paging in paired IDE windows. / Проверить страницы массивов в парной IDE."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_run_console import ROOT, build_movie, paired_exchange

OBSERVER = Path(__file__).with_name("paired-dis-paged-watch.as")  # AS checks in the presentation owner.
APPLY_OBSERVER = OBSERVER.with_name("paired-dis-paged-watch-apply.as")  # Rebuild actions from the same presenter.
SOURCE = ROOT / "ide/dis/tests/paged_watch_target.b"  # Ordinary Limbo source loaded in the editor.
MARKER = "PASS paired Dis Watch restored the pinned range and source tab after Apply, Step and Continue"  # Expected trace.


# EN: Launch the real paired desktop and locally debug the source in both dispatch modes.
# RU: Запустить парный рабочий стол и отладить локальный исходник в обоих режимах.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="dis-paged-watch-") as directory:
        root = Path(directory)
        assets = root / "assets"
        assets.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, assets / module.name)
        copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl, (APPLY_OBSERVER, OBSERVER), fps=10)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            work.mkdir()
            copy2(SOURCE, work / SOURCE.name)

            # EN/RU: Open the normal source document. / Открыть штатный документ с исходником.
            def desktop(connection):
                return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets,
                        "--document", "/" + SOURCE.name, "--", "--native-spawn", mode,
                        assets / "desktop-paired.dis")

            # EN/RU: Run the paired presentation owner. / Запустить парный процесс представления.
            def player(connection):
                return (args.player, *connection, mode, "--window")

            paired_exchange(work, player, desktop, "PASS MovieClip desktop: independent panes and acknowledged shutdown",
                            (MARKER,), timeout=40)
            if (work / SOURCE.name).read_bytes() != SOURCE.read_bytes() or any(
                path.suffix in {".dis", ".sbl"} for path in work.iterdir()
            ):
                raise RuntimeError(f"{mode}: local Apply wrote a source or image to the workspace")
            print(f"{mode} {MARKER}", flush=True)


if __name__ == "__main__":
    main()
