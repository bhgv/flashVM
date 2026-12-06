# Copyright (c) 2026 bhgv
# EN: Move the stock paired desktop and save its open document from the same window.
# RU: Перенести штатный парный рабочий стол и сохранить открытый документ из того же окна.
from contextlib import ExitStack
from pathlib import Path
import os
import shlex
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]  # Repository holding the paired application and fixtures.
RUNTIME_TESTS = ROOT / "disVM/runtime"  # Shared private debugger harness.
sys.path.insert(0, str(RUNTIME_TESTS))

from debugger.client import PipeDebugger
from test_migration_cases import await_phase, receive, stage
from test_migration_resources import carriers
from test_owner_location import compile_image
from test_retained_debug import require


# EN: Link the production player objects with this fixture's SDL wrappers.
# RU: Связать штатные объекты плеера с обёртками SDL этой проверки.
def wrap_player(build, work):
    sdl = build / "bundled/sdl2/upstream"
    obj = work / "paired-migration-input.o"
    fixture = ROOT / "ide/tests/paired-migration-input.c"
    compiler = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run([*compiler, "-std=c99", "-Wall", "-Wextra", "-Werror",
                    "-I", sdl / "include/SDL2", "-I", sdl / "include-config-release/SDL2",
                    "-c", fixture, "-o", obj], check=True)
    link = shlex.split((build / "CMakeFiles/flashvm_styx_player.dir/link.txt").read_text())
    output = link.index("-o")
    player = work / "desktop-move-player"
    link[output + 1] = player
    link[output:output] = [obj, "-Wl,--wrap=SDL_PollEvent", "-Wl,--wrap=SDL_WaitEventTimeout"]
    subprocess.run(link, cwd=build, check=True)
    return player


# EN: Wait for an observable application result and fail promptly if a process exits prematurely.
# RU: Дождаться видимого результата приложения и сообщить о преждевременном выходе процесса.
def wait_for(predicate, description, *processes):
    deadline = time.monotonic() + 15
    while time.monotonic() < deadline:
        if predicate():
            return
        if any(process.poll() is not None for process in processes):
            break
        time.sleep(0.02)
    raise RuntimeError(description)


# EN: Wait for the desktop's attached event loop, after it has started its worker owners.
# RU: Дождаться подключённого цикла событий рабочего стола после запуска его владельцев.
def desktop_loop(source, pid):
    status = source.command(f"status {pid}")
    return status.get("module") == "DesktopIDE" and status.get("opcode") == 1 and status["steps"] > 1000


# EN: Run the production Limbo program and SWF with an SDL fixture whose edit is gated by activation.
# RU: Запустить штатные программу Limbo и SWF, разрешив ввод SDL только после переноса.
def verify(package, runtime, player, first, second, mode):
    contents = b"original\n"
    for location in (first, second):
        (location / "move-note.b").write_bytes(contents)
    for marker in ("desktop-ready", "desktop-edit", "desktop-typed", "desktop-save", "desktop-quit"):
        (first / marker).unlink(missing_ok=True)
    processes = []
    with ExitStack() as stack:
        primary, ui = (stack.enter_context(x) for x in carriers())
        transfer, destination = (stack.enter_context(x) for x in carriers())
        player_proc = subprocess.Popen(
            [player, "--fd", str(ui.fileno()), mode, "--window", "--capture", "desktop.ppm"],
            cwd=first, env=dict(os.environ, SDL_VIDEODRIVER="dummy"),
            pass_fds=(ui.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        processes.append(player_proc)
        ui.close()
        receiver = stack.enter_context(receive(runtime, second, destination, mode))
        processes.append(receiver)
        try:
            source = PipeDebugger(
                runtime, ["--native-spawn", "--migration-source", mode, package / "desktop-paired.dis"],
                launcher=("--styx-mount-fd", str(primary.fileno()), "--at", "/rpc", "--assets", str(package),
                          "--document", "/move-note.b", "--library-bidir-fd", str(transfer.fileno()),
                          "--library-at", "/transfer", "--migration-at", "/transfer", "--"),
                cwd=first, pass_fds=(primary.fileno(), transfer.fileno()),
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            )
            processes.append(source.process)
            stack.callback(source.close)
            primary.close()
            transfer.close()
            wait_for(lambda: (first / "desktop-ready").exists(), "original SDL window did not take focus", *processes)
            pid = source.command("list 0")["pid"]
            require(pid > 0, "desktop owner is absent")
            wait_for(lambda: desktop_loop(source, pid), "DesktopIDE did not enter its paired event loop", *processes)
            stage(source, pid)
            await_phase(source, "waiting")
            require(not source.command(f"status {pid}").get("ok"), "source owner still runs")

            (first / "desktop-edit").touch()
            wait_for(lambda: (first / "desktop-typed").exists(), "the original SDL window stopped accepting input",
                     *processes)
            time.sleep(0.5)
            (first / "desktop-save").touch()
            saved = second / "move-note.b"
            wait_for(lambda: saved.read_bytes() == b"after-move original\n",
                     "the same SDL editor did not save its changed document at the receiver", *processes)
            require((first / "move-note.b").read_bytes() == contents, "source document was changed")
            (first / "desktop-quit").touch()
            await_phase(source, "completed")
            for process in reversed(processes):
                output, _ = process.communicate(timeout=10)
                require(not process.returncode, output)
            capture = (first / "desktop.ppm").read_bytes()
            require(capture.startswith(b"P6\n") and len(set(capture[-65536:])) > 8, "capture lacks the actual UI")
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            for process in processes:
                if process.poll() is None:
                    process.kill()
            reports = [p.communicate(timeout=5)[0] for p in processes]
            files = [(str(location), (location / "move-note.b").read_bytes()) for location in (first, second)]
            raise RuntimeError(f"{mode}: {error}, documents {files!r}\n" + "\n".join(reports)) from error


# EN: Use the packaged desktop, a native DisVM executable and the matching paired FlashVM build.
# RU: Использовать рабочий стол из пакета, нативный DisVM и соответствующую парную сборку FlashVM.
def main():
    package, runtime, build = (Path(arg).resolve() for arg in sys.argv[1:])
    with TemporaryDirectory(prefix="desktop-move-") as work:
        work = Path(work)
        player = wrap_player(build, work) if build.is_dir() else build
        first, second = work / "first", work / "second"
        first.mkdir()
        second.mkdir()
        compile_image(runtime.parent / "limbo-native", ROOT / "disVM/upstream/module", RUNTIME_TESTS,
                      ROOT / "disVM/examples/remote-scalar/styx-owner.b", second / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            verify(package, runtime, player, first, second, mode)
            print(f"PASS {mode}: the same DesktopIDE window saved only on the receiver", flush=True)


if __name__ == "__main__":
    main()
