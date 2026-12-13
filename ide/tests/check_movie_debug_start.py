# Copyright (c) 2026 bhgv
# EN: Verify the paired AS2 Debug Start control with and without source symbols.
# RU: Проверить команду запуска отладки AS2 в парном режиме с символами и без них.
import argparse
import os
from pathlib import Path
from tempfile import TemporaryDirectory

from check_movie_debugger import scene
from check_paired_desktop import build_movie
from check_scene_timeline import run_grid


# EN: Build the stock desktop plus its observer and run a scripted scene in both engines.
# RU: Собрать штатную IDE с наблюдателем и запустить сцену со скриптом в обоих движках.
def main():
    parser = argparse.ArgumentParser(description="Exercise the AS2 Debug Start control in the paired IDE")
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    source = scene(False, 'trace("DEBUG START FRAME");\nthis.stop();')
    with TemporaryDirectory(prefix="paired-movie-debug-start-") as work:
        root = Path(work)
        observer = Path(__file__).with_name("paired-movie-debug-start.as")
        variants = (("with-swd", "false", ("PASS Debug Start stopped in the frame source",)),
                    ("without-swd", "true", ("PASS fixture removed SWD from the scripted movie",
                                             "PASS Debug Start stopped at the first AVM1 action without SWD",
                                             "PASS Debug Start ran the frame script without SWD")))
        for variant, omit_swd, traces in variants:
            setting = root / f"{variant}.as"
            setting.write_text(f"debugStartWithoutSWD = {omit_swd};\n", encoding="ascii")
            movie = build_movie(root / f"{variant}.swf", args.as2, args.fir, args.swl, (setting, observer), fps=1)
            for mode in ("--no-jit", "--jit"):
                run_grid(args, root / f"{variant}-{mode[2:]}", movie, mode, source, "", traces)
                print(f"PASS Debug Start {variant} in {mode}", flush=True)


if __name__ == "__main__":
    main()
