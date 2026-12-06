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


def main():
    """Compile the real asinc fixture and check both engines on live sessions."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "player", "as2", "fir", "swl", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="flash-debug-tasks-") as directory:
        work = Path(directory)
        ir = work / "tasks.fir"
        optimized = work / "tasks.opt.fir"
        obj = work / "tasks.swo"
        subprocess.run((args.as2, Path(__file__).resolve().with_name("flash-debug-tasks.as"), ir),
                       check=True, timeout=20)
        subprocess.run((args.fir / "fir1_opt", ir, optimized), check=True, timeout=20)
        subprocess.run((args.fir / "fir1", "object", optimized, obj), check=True, timeout=20)
        subprocess.run((args.swl, "link", work / "tasks.swf", obj), check=True, timeout=20)
        image = compile_image(SimpleNamespace(limbo=args.limbo, source=ROOT / "disVM"),
                              work, ROOT / "ide/dis/tests/flash_debug_tasks.b", "check.dis")
        for mode, engine, tcp in (("--no-jit", "0", False), ("--jit", "1", True)):
            paired_exchange(
                work,
                lambda connection: [args.player, *connection, mode],
                lambda connection: [args.runtime, *connection, "--at", "/rpc", "--",
                                    "--native-spawn", mode, image.name],
                f"PASS independent AS task debugging dispatch={engine}",
                ("asinc target ready",),
                tcp=tcp,
            )


if __name__ == "__main__":
    main()
