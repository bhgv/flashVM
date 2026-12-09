# Copyright (c) 2026 bhgv
"""Exercise uncaught Limbo and AS2 owner errors. / Проверить стеки при падении Limbo и AS2."""

import argparse
import os
from pathlib import Path
import re
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # Repository defining the normal desktop entry.
sys.path.insert(0, str(ROOT / "ide"))
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from build_paired_view import build_movie
from run import stream_pair

LIMBO = """implement DesktopIDE;
DesktopIDE: module {init, initpaired: fn();};
init() { diagnosticOuter(); }
diagnosticOuter() { diagnosticLeaf(); }
diagnosticLeaf() { raise "Limbo traceback probe"; }
initpaired() { diagnosticOuter(); }
"""  # Trap inside the normal Dis IDE entry.

ACTION = """function diagnosticLeaf() {
    var failed = Async.post(7);
}
function diagnosticOuter() {
    var failed = _root.diagnosticLeaf();
}
function onDesktopRecord() {
    var failed = _root.diagnosticOuter();
}
"""  # A non-callable Async.post argument fails in an actual presentation event.


# EN: Check both nested frames and their physical source lines in stderr.
# RU: Проверить оба вложенных кадра и их строки исходника в stderr.
def require_frames(stderr, headline, file, inner, outer):
    if headline not in stderr or "Backtrace:\n" not in stderr:
        raise RuntimeError(stderr)
    frames = [line for line in stderr.splitlines() if line.startswith("  at ")]
    for index, (function, line) in enumerate((inner, outer)):
        if len(frames) <= index or function not in frames[index] or f"{file}:{line}" not in frames[index]:
            raise RuntimeError(stderr)


# EN: Use the normal launch path with and without a companion Limbo symbol map.
# RU: Использовать обычный запуск с картой Limbo и без неё.
def verify_limbo(args, root):
    source = root / "limbo_fault.b"
    source.write_text(LIMBO)
    image = root / "desktop-ide.dis"
    subprocess.run((args.limbo, "-g", "-o", image, source), check=True, timeout=15)
    for mode in ("--no-jit", "--jit"):
        run = subprocess.run((args.disvm / "disvm", "--native-spawn", mode, image), cwd=root,
                             capture_output=True, text=True, timeout=15)
        if not run.returncode or "Limbo traceback probe" not in run.stderr:
            raise RuntimeError(run.stderr)
        require_frames(run.stderr, "Dis IDE: uncaught Limbo error", source.name,
                       ("diagnosticLeaf", 5), ("diagnosticOuter", 4))
    image.with_suffix(".sbl").rename(root / "limbo_fault.sbl")
    run = subprocess.run((args.disvm / "disvm", "--native-spawn", "--no-jit", image), cwd=root,
                         capture_output=True, text=True, timeout=15)
    if not run.returncode or not re.search(r"  at .*desktop-ide\.dis \(pc \d+\)", run.stderr):
        raise RuntimeError(run.stderr)


# EN: Run both real owners and collect the failing owner's stderr before retiring its peer.
# RU: Запустить обоих штатных владельцев и прочитать stderr сбойного владельца до остановки второго.
def fail_pair(args, assets, work, mode, action):
    client, server = stream_pair()
    with client, server, subprocess.Popen(
        (args.player, "--fd", str(server.fileno()), "--window", mode, "--symbols", assets / "desktop-view.swd"),
        cwd=work, pass_fds=(server.fileno(),), stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE if action else subprocess.DEVNULL, text=True,
    ) as player:
        server.close()
        with subprocess.Popen(
            (args.disvm / "disvm", "--styx-mount-fd", str(client.fileno()), "--at", "/rpc", "--assets", assets,
             "--", "--native-spawn", mode, assets / "desktop-paired.dis"),
            cwd=work, pass_fds=(client.fileno(),), stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL if action else subprocess.PIPE, text=True,
        ) as desktop:
            client.close()
            owner = player if action else desktop
            try:
                _, stderr = owner.communicate(timeout=20)
            finally:
                if desktop.poll() is None:
                    desktop.kill()
                if player.poll() is None:
                    player.kill()
    if not owner.returncode:
        raise RuntimeError(stderr)
    return stderr


# EN: Assert source locations from the real owner's matched ActionScript map.
# RU: Проверить координаты из карты ActionScript штатного владельца.
def verify_actionscript(args, assets, work, mode):
    stderr = fail_pair(args, assets, work, mode, action=True)
    require_frames(stderr, "uncaught ActionScript error", "as_fault.as",
                   ("diagnosticLeaf", 2), ("diagnosticOuter", 5))
    # A mode request permits fallback, but no-jit may never report an emitted frame.
    if mode == "--no-jit" and ", JIT)" in stderr:
        raise RuntimeError(stderr)


# EN: Build matching symbols and verify both host engines using the actual CLI owners.
# RU: Собрать согласованные символы и проверить оба режима штатными владельцами CLI.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="ide-backtrace-") as directory:
        root = Path(directory)
        verify_limbo(args, root)
        assets = root / "assets"
        assets.mkdir()
        for pattern in ("*.dis", "*.sbl"):
            for path in args.disvm.glob(pattern):
                copy2(path, assets / path.name)
        copytree(ROOT / "ide/assets/fonts", assets / "fonts")
        probe = root / "as_fault.as"
        probe.write_text(ACTION)
        build_movie(assets / "desktop-view.swf", args.as2, args.fir, args.swl, (probe,), symbols=True)
        for mode in ("--no-jit", "--jit"):
            verify_actionscript(args, assets, root, mode)
            print(f"PASS {mode}: IDE backtraces in Limbo and ActionScript with source locations", flush=True)
        copy2(root / "desktop-ide.dis", assets / "desktop-ide.dis")
        copy2(root / "limbo_fault.sbl", assets / "desktop-ide.sbl")
        stderr = fail_pair(args, assets, root, "--jit", action=False)
        require_frames(stderr, "Dis IDE: uncaught Limbo error", "limbo_fault.b",
                       ("diagnosticLeaf", 5), ("diagnosticOuter", 4))
        print("PASS paired Limbo backtrace resolved symbols from the mounted IDE package", flush=True)


if __name__ == "__main__":
    main()
