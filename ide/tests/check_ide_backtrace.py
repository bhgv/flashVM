# Copyright (c) 2026 bhgv
"""Exercise uncaught Limbo and AS2 errors, including detached AS2 tasks.
Проверить стеки при падении Limbo и AS2, включая отдельные задачи AS2.
"""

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
from check_scene_timeline import run_grid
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
asinc function diagnosticWorker() {
    function diagnosticWorkerLeaf() {
        var failed = Async.post(7);
    }
    var failed = diagnosticWorkerLeaf();
}
function onDesktopRecord() {
    if (!diagnosticStarted) {
        diagnosticStarted = true;
        diagnosticJob = _root.diagnosticWorker();
        var watched = diagnosticJob.onDone(function(reply) {
            if (String(reply.status) == "-3") {
                var failed = _root.diagnosticOuter();
            }
        });
    }
}
"""  # An actual worker call fails, then the owner receives its original failure status.


# EN: Check both nested frames and their physical source lines in stderr.
# RU: Проверить оба вложенных кадра и их строки исходника в stderr.
def require_frames(stderr, headline, file, inner, outer):
    if headline not in stderr or "Backtrace:\n" not in stderr:
        raise RuntimeError(stderr)
    frames = [line for line in stderr.splitlines() if line.startswith("  at ")]
    for index, (function, line) in enumerate((inner, outer)):
        if (len(frames) <= index or not re.search(rf"\b{re.escape(function)}\b", frames[index])
                or not re.search(rf"{re.escape(file)}:{line}(?=[: ])", frames[index])):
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
def fail_pair(args, assets, work, mode, action, *, symbols=True):
    options = ("--symbols", assets / "desktop-view.swd") if symbols else ()
    client, server = stream_pair()
    with client, server, subprocess.Popen(
        (args.player, "--fd", str(server.fileno()), "--window", mode, *options),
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
    header = "FlashVM: uncaught ActionScript error"
    records = [header + record for record in stderr.split(header)[1:] if "as_fault.as:" in record]
    if len(records) != 2 or not re.match(r".+ in asinc worker #[1-9]\d* \(invalid argument, status -3\)", records[0]):
        raise RuntimeError(stderr)
    require_frames(records[0], "in asinc worker", "as_fault.as",
                   ("diagnosticWorkerLeaf", 9), ("diagnosticWorker", 8))
    require_frames(records[1], header + " (", "as_fault.as",
                   ("diagnosticLeaf", 2), ("diagnosticOuter", 5))
    # A mode request permits fallback, but no-jit may never report an emitted frame.
    if mode == "--no-jit" and ", JIT)" in stderr:
        raise RuntimeError(stderr)


# EN: Without symbols, keep the known worker binding and physical AVM1 offset.
# RU: Без символов сохранить известное имя задачи и смещение команды AVM1.
def verify_worker_without_symbols(args, assets, work):
    stderr = fail_pair(args, assets, work, "--no-jit", action=True, symbols=False)
    if ("in asinc worker #" not in stderr or "as_fault.as:" in stderr
            or not re.search(r"  at diagnosticWorker \(AVM1 \+\d+, interpreted\)", stderr)):
        raise RuntimeError(stderr)


# EN: Use a real ELF symbol and its installed file identity for the native-link probe.
# RU: Взять настоящий символ ELF и идентификатор файла для проверки нативной ссылки.
def native_fixture(player, reports):
    table = subprocess.check_output(("nm", "-n", player), text=True, timeout=10)
    address = next(row.split()[0] for row in table.splitlines() if row.endswith(" T main"))
    status = player.stat()
    identity = 14695981039346656037
    for field in (status.st_dev, status.st_ino, status.st_size,
                  status.st_mtime_ns // 10**9, status.st_mtime_ns % 10**9):
        identity = ((identity ^ field) * 1099511628211) & ((1 << 64) - 1)
    (reports / "native-flashvm.txt").write_text(
        f"FlashVM: native crash\nThread 1\n  #0 0x{address} {player}+0x{address} @{identity:x}\n")
    path = "flashVM/src/styxrpc/player_main.c"
    return path, (ROOT / path).read_bytes()


# EN: Build matching symbols and verify both host engines using the actual CLI owners.
# RU: Собрать согласованные символы и проверить оба режима штатными владельцами CLI.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "limbo", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--clipboard-player", type=lambda path: Path(path).resolve(),
                        help="also drive Copy via the SDL input and clipboard test adapter")
    parser.add_argument("--clipboard-driver", choices=("x11", "wayland"),
                        help="use this desktop backend for the recovery and clipboard stage")
    args = parser.parse_args()
    if args.clipboard_driver and not args.clipboard_player:
        parser.error("--clipboard-driver requires --clipboard-player")
    args.native_events = None
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="ide-backtrace-") as directory:
        root = Path(directory)
        reports = root / "reports"
        reports.mkdir(mode=0o700)
        os.environ["FVM_IDE_CRASH_DIR"] = str(reports)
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
        verify_worker_without_symbols(args, assets, root)
        print("PASS asinc worker backtrace keeps its binding and bytecode offset without SWD", flush=True)
        for mode in ("--no-jit", "--jit"):
            verify_actionscript(args, assets, root, mode)
            print(f"PASS {mode}: IDE backtraces in Limbo, ActionScript owner and asinc worker", flush=True)
        copy2(root / "desktop-ide.dis", assets / "desktop-ide.dis")
        copy2(root / "limbo_fault.sbl", assets / "desktop-ide.sbl")
        stderr = fail_pair(args, assets, root, "--jit", action=False)
        require_frames(stderr, "Dis IDE: uncaught Limbo error", "limbo_fault.b",
                       ("diagnosticLeaf", 5), ("diagnosticOuter", 4))
        print("PASS paired Limbo backtrace resolved symbols from the mounted IDE package", flush=True)
        require_frames((reports / "flashvm.txt").read_text(), "uncaught ActionScript error", "as_fault.as",
                       ("diagnosticLeaf", 2), ("diagnosticOuter", 5))
        require_frames((reports / "disvm.txt").read_text(), "Dis IDE: uncaught Limbo error", "limbo_fault.b",
                       ("diagnosticLeaf", 5), ("diagnosticOuter", 4))
        observer = Path(__file__).with_name("paired-crash-recovery.as")
        extra_files = (("as_fault.as", ACTION), ("assets/source/app/limbo_fault.b", LIMBO))
        if args.clipboard_player:
            test = observer.read_text().replace("crashProbeNativeClipboard = false;", "crashProbeNativeClipboard = true;")
            observer = root / observer.name
            observer.write_text(test)
            args.player = args.clipboard_player
            if args.clipboard_driver:
                os.environ["SDL_VIDEODRIVER"] = args.clipboard_driver
            extra_files += (native_fixture(args.player, reports),)
            (reports / "threads-flashvm.txt").write_text(
                "Thread snapshot fixture\n" + ("  #0 a saved diagnostic frame\n" * 190) + "Clipboard tail probe\n")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), symbols=True)
        traces = ("PASS previous backtrace opened and Copy copied every frame",
                  "PASS closing the report acknowledges it",
                  "PASS the running IDE opened a fresh asinc backtrace without old stacks",
                  "PASS a frame click opened and marked source line 2",
                  "PASS a Limbo frame click opened and marked packaged source line 5")
        if args.clipboard_player:
            traces += ("PASS SDL clipboard readback matches the complete report",
                       "PASS a native frame click resolved the matching ELF and opened C source",
                       "PASS both report page buttons preserve the full copied text")
        run_grid(args, root / "restarted", movie, "--jit", "", "", traces,
                 extra_files=extra_files, document=None)
        if "crashProbeWorker" not in (reports / "flashvm-worker.txt").read_text():
            raise RuntimeError("fresh asinc backtrace was not persisted")
        print("PASS report persisted across restart, copied and reopened on a new failure", flush=True)


if __name__ == "__main__":
    main()
