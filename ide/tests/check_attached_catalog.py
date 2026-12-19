# Copyright (c) 2026 bhgv
"""Check embedded source tabs through a real Dis IDE and a separate FlashVM."""

import argparse
import os
from pathlib import Path
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory

from check_paired_desktop import build_movie

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import prepare_debug_pair, stream_pair

MARKERS = (
    "PASS attached debugger opened unexecuted embedded script before Start",
    "PASS attached debugger stopped on a source condition with both tabs retained",
)


# EN: Mount the target at the debugger's ordinary capability path; native input targets only the view.
# RU: Смонтировать цель по штатному пути отладчика. Нативный ввод направляется только в представление.
def run(args, work, mode, markers=MARKERS, module="catalog-desktop.dis", native_events=None):
    client, view = stream_pair()
    debug, target = stream_pair()
    env = None if native_events is None else {**os.environ, "LD_PRELOAD": str(native_events)}
    with client, view, debug, target, (work / "desktop.log").open("w") as log:
        player = subprocess.Popen([args.player, "--fd", str(view.fileno()), mode, "--window"],
                                  cwd=work, pass_fds=(view.fileno(),), env=env, stdout=log, stderr=subprocess.STDOUT)
        guest = subprocess.Popen([args.player, "--fd", str(target.fileno()), mode, "--symbols", "debug.swd"],
                                 cwd=work, pass_fds=(target.fileno(),))
        with player, guest:
            view.close()
            target.close()
            try:
                result = subprocess.run(
                    [args.disvm / "disvm", "--styx-mount-fd", str(client.fileno()), "--at", "/rpc",
                     "--assets", work / "assets", "--library-bidir-fd", str(debug.fileno()),
                     "--library-at", "/debug-target", "--", mode, module],
                    cwd=work, pass_fds=(client.fileno(), debug.fileno()), capture_output=True, text=True, timeout=40,
                )
                client.close()
                debug.close()
                player.wait(timeout=5)
                guest.wait(timeout=5)
            except subprocess.TimeoutExpired as error:
                report = (work / "desktop.log").read_text()
                raise RuntimeError(f"Attached desktop timed out in {mode}\n{report}") from error
            finally:
                for process in (player, guest):
                    if process.poll() is None:
                        process.kill()
    report = (work / "desktop.log").read_text()
    if result.returncode or player.returncode or guest.returncode or any(marker not in report for marker in markers):
        raise RuntimeError(result.stdout + result.stderr + report)
    print(f"PASS attached debugger {mode}", flush=True)


def main():
    """Compile the real observer and repeat it for both dispatch engines."""
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="attached-debug-catalog-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-debug-catalog.as")
        movie = root / "desktop-view.swf"
        build_movie(movie, args.as2, args.fir, args.swl, (observer,))
        subprocess.run([args.limbo, "-I", ROOT / "disVM/upstream/module", "-o", root / "catalog-desktop.dis",
                        ROOT / "ide/dis/tests/attached_catalog_desktop.b"], check=True, timeout=15)
        for mode in ("--no-jit", "--jit"):
            work = root / mode[2:]
            assets = work / "assets"
            assets.mkdir(parents=True)
            copy2(root / "catalog-desktop.dis", work)
            for image in args.disvm.glob("*.dis"):
                copy2(image, assets / image.name)
            copytree(args.disvm / "fonts", assets / "fonts")
            copy2(movie, assets / movie.name)
            prepare_debug_pair(work, workspace_source=False)
            run(args, work, mode)


if __name__ == "__main__":
    main()
