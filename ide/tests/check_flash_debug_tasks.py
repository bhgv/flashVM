# Copyright (c) 2026 bhgv
"""Check detached AS2 task debugging through the production paired player."""

import argparse
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import compile_image, paired_exchange
from check_local_movie_debugger import task_source_pair


# EN: Compile a real AVM1 closure fixture and preserve the input's source layout.
# RU: Скомпилировать настоящее замыкание AVM1 и сохранить раскладку исходника.
def compile_task_fixture(args, work, source):
    ir = work / "tasks.fir"
    optimized = work / "tasks.opt.fir"
    obj = work / "tasks.swo"
    for command in ((args.as2, source, ir), (args.fir / "fir1_opt", ir, optimized),
                    (args.fir / "fir1", "object", optimized, obj),
                    (args.swl, "link", work / "tasks.swf", obj)):
        subprocess.run(command, check=True, timeout=20)


def main():
    """Compile real asinc fixtures and check both engines on live sessions."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "player", "as2", "fir", "swl", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flash-debug-tasks-") as directory:
        work = Path(directory)
        image = compile_image(SimpleNamespace(limbo=args.limbo, source=ROOT / "disVM"),
                              work, ROOT / "ide/dis/tests/flash_debug_tasks.b", "check.dis")
        for name, mapped, duplicate in (
            ("independent AS task debugging", False, False),
            ("mapped AS task breakpoint", True, False),
            ("exact source for identical AS task bodies", True, True),
        ):
            fixture = "flash-debug-duplicate-tasks.as" if duplicate else "flash-debug-tasks.as"
            source = Path(__file__).with_name(fixture)
            if not mapped:
                # The collective test needs continuing AVM1 checkpoints on the timeline.
                # Групповой тест требует повторяющихся контрольных точек шкалы.
                active = work / "running-timeline.as"
                active.write_text(source.read_text() + "\n_root.onEnterFrame = function() { var beat = 0; };\n")
                source = active
            compile_task_fixture(args, work, source)
            symbols = []
            if mapped:
                movie, swd = task_source_pair(work / "tasks.swf", source, duplicate)
                (work / "tasks.swf").write_bytes(movie)
                (work / "tasks.swd").write_bytes(swd)
                symbols = ["--symbols", "tasks.swd"]
            if duplicate:
                (work / "distinct-module").touch()
            for mode, engine, tcp in (("--no-jit", "0", False), ("--jit", "1", True)):
                paired_exchange(
                    work,
                    lambda connection: [args.player, *connection, mode, *symbols],
                    lambda connection: [args.runtime, *connection, "--at", "/rpc", "--",
                                        "--native-spawn", mode, image.name],
                    f"PASS {name} dispatch={engine}",
                    ("asinc target ready",),
                    tcp=tcp,
                )


if __name__ == "__main__":
    main()
