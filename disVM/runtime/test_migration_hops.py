# Copyright (c) 2026 bhgv
# EN: Keep the same native FlashVM terminal across two consecutive moves.
# RU: Сохранить один нативный терминал FlashVM при двух последовательных переносах.
from concurrent.futures import ThreadPoolExecutor
from contextlib import ExitStack
from pathlib import Path
import shutil
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_cases import await_phase, receive, stage
from test_migration_resources import carriers
from test_migration_resume import marker
from test_owner_location import compile_image
from test_retained_debug import require


# EN: Check both the independently running listener and the restored resident in the middle process.
# RU: Проверить отдельно работающий слушатель и восстановленного резидента промежуточного процесса.
def stages_in_middle(middle):
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        listener = middle.command("list 0")["pid"]
        if listener:
            guest = middle.command(f"list {listener}")["pid"]
            if guest:
                status = middle.command(f"status {guest}")
                if status["module"] == "PairedMove":
                    return listener, guest
        time.sleep(0.01)
    raise RuntimeError("middle DisVM did not restore the presentation owner")


# EN: Connect the real player and three DisVMs over separate loopback TCP carriers.
# RU: Соединить настоящий плеер и три DisVM отдельными TCP-потоками loopback.
def verify(runtime, player, first, second, third, mode):
    processes = []
    with ExitStack() as stack:
        primary, presentation = (stack.enter_context(x) for x in carriers())
        first_client, first_server = (stack.enter_context(x) for x in carriers())
        second_client, second_server = (stack.enter_context(x) for x in carriers())
        processes.append(stack.enter_context(subprocess.Popen(
            [player, "--fd", str(presentation.fileno()), mode], cwd=first,
            pass_fds=(presentation.fileno(),), stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True,
        )))
        presentation.close()
        processes.append(stack.enter_context(receive(runtime, third, second_server, mode)))
        pool = stack.enter_context(ThreadPoolExecutor(max_workers=1))
        middle_start = pool.submit(
            PipeDebugger, runtime, ("--native-spawn", mode, "--migration-source", "owner.dis"),
            launcher=("--styx-serve-fd", str(first_server.fileno()), "--persistent", "--receive-for-transfer",
                      "moved.dis", "--library-bidir-fd", str(second_client.fileno()), "--library-at", "/next",
                      "--migration-at", "/next", "--"), cwd=second, pass_fds=(first_server.fileno(), second_client.fileno()),
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, "pairedmove.dis"],
            launcher=("--styx-mount-fd", str(primary.fileno()), "--at", "/rpc", "--library-bidir-fd",
                      str(first_client.fileno()), "--library-at", "/transfer", "--migration-at", "/transfer", "--"),
            cwd=first, pass_fds=(primary.fileno(), first_client.fileno()), stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True,
        )
        processes.append(source.process)
        middle = middle_start.result(timeout=8)
        processes.append(middle.process)
        primary.close()
        first_client.close()
        first_server.close()
        second_client.close()
        stack.callback(source.close)
        stack.callback(middle.close)
        try:
            marker(source.process, "mounted paired player ready")
            stage(source, source.command("list 0")["pid"])
            await_phase(source, "waiting")
            listener, guest = stages_in_middle(middle)
            stage(middle, guest)
            await_phase(middle, "waiting")
            require(middle.command(f"status {listener}").get("ok"), "repeated move paused the listener")
            (third / "proceed").touch()
            await_phase(middle, "completed")
            await_phase(source, "completed")
            for process in reversed(processes):
                output, _ = process.communicate(timeout=10)
                require(not process.returncode, output)
            require((third / "provider-result.txt").read_bytes() == b"same terminal after transfer\n",
                    "the last host did not use the original live terminal")
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            for process in processes:
                if process.poll() is None:
                    process.kill()
            reports = [f"{p.returncode}: {p.communicate(timeout=5)[0]}" for p in processes]
            raise RuntimeError(f"{mode}: {error}\n" + "\n".join(reports)) from error


# EN: Build the programs for the packaged player and run the real handoff twice per engine.
# RU: Собрать программы для плеера из пакета и выполнить два переноса в каждом движке.
def main():
    runtime, player, compiler, include, movie = (Path(arg).resolve() for arg in sys.argv[1:])
    root = Path(__file__).resolve().parent
    examples = root.parent / "examples"
    with TemporaryDirectory(prefix="hops-") as work:
        first, second, third = (Path(work) / name for name in ("first", "second", "third"))
        for directory in (first, second, third):
            directory.mkdir()
        shutil.copyfile(movie, first / "terminal.swf")
        compile_image(compiler, include, root, examples / "live-migration/pairedmove.b", first / "pairedmove.dis")
        for directory in (second, third):
            compile_image(compiler, include, root, examples / "remote-scalar/styx-owner.b", directory / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            (third / "proceed").unlink(missing_ok=True)
            (third / "provider-result.txt").write_bytes(b"")
            verify(runtime, player, first, second, third, mode)
            print(f"PASS {mode}: two moves, original terminal and queued reply", flush=True)


if __name__ == "__main__":
    main()
