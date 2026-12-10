# Copyright (c) 2026 bhgv
"""Exercise paced SDL2 editor input. / Проверить ритм ввода SDL2 в редакторе."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie, paired_exchange

LINE = "// Long source строка 🙂 " + "abcde " * 16 + "\n"  # One Unicode fixture row / Строка с Unicode.
MARKER = "PASS paired long source typing, arrow repeats and Shift selection"  # Final model check / Проверка модели.


# EN: Launch one paired editor and validate its displayed input sequence.
# RU: Запустить редактор пары и проверить последовательность показанного ввода.
def verify(args, package, workspace, mode):
    workspace.mkdir()
    source = LINE * 455 + "// " + "a" * 200
    (workspace / "long.as2").write_text(source, encoding="utf-8")

    # EN/RU: Inject events into the real SDL window / Подать события в штатное окно SDL.
    def player(connection):
        return ("env", f"LD_PRELOAD={args.native_events}", args.player, *connection, mode, "--window")

    # EN/RU: Open the real paired desktop / Запустить штатную пару.
    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", package,
                "--document", "/long.as2", "--", "--native-spawn", mode, package / "desktop-paired.dis")

    paired_exchange(workspace, player, desktop, "PASS MovieClip desktop", (MARKER,), timeout=30)
    records = [row.split() for row in (workspace / "editor-cadence.tsv").read_text().splitlines()]
    if [int(record[0]) for record in records] != list(range(1, 241)):
        raise RuntimeError(f"{mode}: the renderer did not present every input group")
    for start, end in ((0, 96), (96, 160), (160, 224), (224, 240)):
        samples = records[start:end]
        latencies = sorted(float(record[1]) for record in samples)
        presentations = list({record[2]: float(record[3]) for record in samples}.values())
        count = len(presentations)
        gap = max((after - before for before, after in zip(presentations, presentations[1:])), default=0)
        if count < (end - start) // 4:
            raise RuntimeError(f"{mode}: only {count} caret frames for {end - start} events")
        print(f"{mode} inputs {start + 1}–{end}: {count} frames, "
              f"p95 {latencies[(len(latencies) * 95 + 99) // 100 - 1]:.1f} ms, "
              f"max {latencies[-1]:.1f} ms, longest gap {gap:.1f} ms", flush=True)


# EN: Build the movie with the visual probe and check both dispatch modes.
# RU: Собрать SWF с меткой проверки и проверить оба режима исполнения.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "native-events"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "offscreen")
    os.environ.setdefault("SDL_RENDER_DRIVER", "software")
    with TemporaryDirectory(prefix="editor-cadence-") as directory:
        root = Path(directory)
        package = root / "assets"
        package.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, package / module.name)
        here = Path(__file__).resolve().parent
        copytree(here.parent / "assets/fonts", package / "fonts")
        build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl,
                    (here / "paired-editor-cadence.as",))
        for mode in ("--jit", "--no-jit"):
            verify(args, package, root / mode[2:], mode)


if __name__ == "__main__":
    main()
