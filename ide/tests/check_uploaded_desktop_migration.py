# Copyright (c) 2026 bhgv
# EN: Upload DesktopIDE, select an external FlashVM, then move the desktop with its editor receive pending.
# RU: Загрузить DesktopIDE, выбрать внешнюю FlashVM и перенести рабочий стол с ожидающим приёмом редактора.
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from pathlib import Path
import os
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory
import time

from check_desktop_migration import ROOT, RUNTIME_TESTS, desktop_loop, wait_for, wrap_player
from debugger.client import PipeDebugger
from test_migration_cases import await_phase, stage
from test_migration_resources import carriers
from test_owner_location import compile_image
from test_retained_debug import require


# EN: Stop and reap an exceptional test child. Reuse its diagnostic stream on failure.
# RU: Завершить и дождаться процесса проверки при ошибке, сохранив диагностику.
def stop(process):
    if process.poll() is None:
        process.kill()
    return process.communicate(timeout=5)[0]


# EN: Delegate exactly the supplied streams. The stack owns failure cleanup and the caller retains the process.
# RU: Выдать указанные потоки. Стек завершает процесс при ошибке, вызывающий получает процесс.
def start(stack, command, folder, *streams, env=None):
    process = subprocess.Popen(command, cwd=folder, env=env, pass_fds=tuple(s.fileno() for s in streams),
                               stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    stack.callback(stop, process)
    for stream in streams:
        stream.close()
    return process


# EN: Walk the source's native PID registry while the hosted launch starts its editor worker.
# RU: Обойти нативный реестр PID источника, пока принятая задача запускает редактор.
def editor_waiting(source):
    pid = 0
    while (pid := source.command(f"list {pid}")["pid"]) != 0:
        status = source.command(f"status {pid}")
        if status.get("module") == "Styxnamed" and status.get("opcode") == 9 and status.get("steps", 0) > 100:
            return True
    return False


# EN: Prove the same SDL window sends a save to the new Dis owner of the uploaded image.
# RU: Проверить, что прежнее окно SDL сохраняет текст у нового владельца загруженного образа Dis.
def verify(package, runtime, player, caller_image, owner_image, work, mode):
    uploader_home, first_home, final_home, screen = (work / name for name in ("upload", "first", "final", "screen"))
    for home in (uploader_home, first_home, final_home, screen):
        home.mkdir()
    for home in (first_home, final_home):
        shutil.copyfile(owner_image, home / "owner.dis")
    with ExitStack() as stack:
        upload, incoming = (stack.enter_context(x) for x in carriers())
        move, outgoing = (stack.enter_context(x) for x in carriers())
        device, export = (stack.enter_context(x) for x in carriers())
        gateway, display = (stack.enter_context(x) for x in carriers())
        window = start(stack, [player, "--fd", str(display.fileno()), mode, "--window", "--capture", "desktop.ppm"],
                       screen, display, env=dict(os.environ, SDL_VIDEODRIVER="dummy"))
        bridge = start(stack, [runtime, "--styx-flashvm-serve-fd", str(export.fileno()),
                               "--player-fd", str(gateway.fileno()), "--assets", package], screen, export, gateway)
        destination = start(stack, [runtime, "--styx-serve-fd", str(outgoing.fileno()), "--persistent", "--assets", package,
                                    "--receive-for-transfer", "moved.dis", "--", "--native-spawn", mode, "owner.dis"],
                            final_home, outgoing)
        workers = stack.enter_context(ThreadPoolExecutor(max_workers=1))
        pending = workers.submit(
            PipeDebugger, runtime, ("--native-spawn", "--migration-source", mode, "owner.dis"),
            launcher=("--styx-serve-fd", str(incoming.fileno()), "--persistent", "--assets", str(package),
                      "--receive-as", "desktop.dis", "--flashvm", "/screens/editor", "--library-fd", str(device.fileno()),
                      "--library-at", "/screens/editor", "--library-bidir-fd", str(move.fileno()),
                      "--library-at", "/transfer", "--migration-at", "/transfer", "--"),
            cwd=first_home, pass_fds=(incoming.fileno(), device.fileno(), move.fileno()),
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        uploader = start(stack, [runtime, "--styx-mount-fd", str(upload.fileno()), "--upload", package / "desktop-paired.dis",
                                 "desktop.dis", "--", "--native-spawn", mode, caller_image], uploader_home, upload)
        source = pending.result(timeout=12)
        stack.callback(source.close)
        stack.callback(stop, source.process)
        for descriptor in (incoming, device, move):
            descriptor.close()
        processes = (uploader, source.process, destination, bridge, window)
        try:
            wait_for(lambda: (screen / "desktop-ready").exists(), "SDL did not focus the uploaded desktop", *processes)
            listener = source.command("list 0")["pid"]
            pid = source.command(f"list {listener}")["pid"]
            require(pid > listener, "uploaded desktop owner is absent")
            wait_for(lambda: desktop_loop(source, pid), "uploaded DesktopIDE did not reach its event loop", *processes)
            wait_for(lambda: editor_waiting(source), "uploaded desktop is not awaiting named editor input", *processes)
            stage(source, pid)
            await_phase(source, "waiting")
            require(not source.command(f"status {pid}").get("ok"), "previous desktop owner still lives")
            require(not (first_home / "desktop.dis").exists(), "upload appeared in the host filesystem")

            (screen / "desktop-edit").touch()
            wait_for(lambda: (screen / "desktop-typed").exists(), "the original window did not send its edit", *processes)
            time.sleep(0.5)
            (screen / "desktop-save").touch()
            time.sleep(0.75)
            (screen / "desktop-name").touch()
            saved = final_home / "moved-note.b"
            wait_for(lambda: saved.is_file() and saved.read_bytes() == b"after-move ",
                     "the original window did not save its edit on the final host", *processes)
            require(not (first_home / saved.name).exists() and not (screen / saved.name).exists(), "save left the final host")
            (screen / "desktop-quit").touch()
            await_phase(source, "completed")
            (uploader_home / "release").touch()
            for process in processes:
                output, _ = process.communicate(timeout=10)
                require(process.returncode == 0, output)
            capture = (screen / "desktop.ppm").read_bytes()
            require(capture.startswith(b"P6\n") and len(set(capture[-65536:])) > 8, "the selected window did not render")
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            roles = ("uploader", "first receiver", "final receiver", "gateway", "player")
            reports = [f"{name} (exit {process.poll()} before cleanup)\n{stop(process)}"
                       for name, process in zip(roles, processes)]
            raise RuntimeError(f"{mode}: {error}\n" + "\n".join(reports)) from error


# EN: Use SDK-enabled package binaries and run the actual transfer in both Dis execution modes.
# RU: Использовать собранный пакет с SDK и выполнить настоящий перенос в обоих движках Dis.
def main():
    package, runtime, build = (Path(arg).resolve() for arg in sys.argv[1:])
    with TemporaryDirectory(prefix="desktop-upload-move-") as temporary:
        work = Path(temporary)
        player = wrap_player(build, work) if build.is_dir() else build
        caller_image, owner_image = work / "caller.dis", work / "owner.dis"
        modules = ROOT / "disVM/upstream/module"
        compile_image(runtime.parent / "limbo-native", modules, RUNTIME_TESTS,
                      ROOT / "ide/tests/paired-migration-caller.b", caller_image)
        compile_image(runtime.parent / "limbo-native", modules, RUNTIME_TESTS,
                      ROOT / "disVM/examples/remote-scalar/styx-owner.b", owner_image)
        for mode in ("--no-jit", "--jit"):
            layout = work / mode[2:]
            layout.mkdir()
            verify(package, runtime, player, caller_image, owner_image, layout, mode)
            print(f"PASS {mode}: uploaded DesktopIDE moved and saved from its original external window", flush=True)


if __name__ == "__main__":
    main()
