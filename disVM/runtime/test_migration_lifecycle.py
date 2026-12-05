# Copyright (c) 2026 bhgv
# EN: Exercise destination-owned jobs and their grace period after a real TCP disconnect.
# RU: Проверить задачи получателя и их время работы после настоящего обрыва TCP.
from contextlib import ExitStack
from pathlib import Path
import selectors
import socket
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Event, Thread
import time

from debugger.client import PipeDebugger
from test_migration_cases import await_phase, receive, stage
from test_migration_disconnect import interrupt
from test_migration_resources import carriers
from test_migration_resume import marker
from test_owner_location import compile_image
from test_retained_debug import require


# EN: Forward both test sockets until the coordinator or one peer closes its stream.
# RU: Передавать данные обоих тестовых сокетов до закрытия потока координатором или стороной.
def forward(left, right):
    try:
        with selectors.DefaultSelector() as ready:
            ready.register(left, selectors.EVENT_READ, right)
            ready.register(right, selectors.EVENT_READ, left)
            while True:
                for key, _ in ready.select():
                    data = key.fileobj.recv(65536)
                    if not data:
                        return
                    key.data.sendall(data)
    except OSError:
        pass
    finally:
        for endpoint in (left, right):
            try:
                endpoint.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass


# EN: Wait for an exact local output without ignoring early process exit.
# RU: Дождаться точного локального результата с учётом преждевременного выхода процесса.
def wait_file(path, expected, process):
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        if path.read_bytes() == expected:
            return
        if process.poll() is not None:
            break
        time.sleep(0.01)
    raise RuntimeError(f"missing {path.name}: {path.read_bytes()!r}")


# EN: Retire every test-owned process and report its output if the scenario fails.
# RU: Завершить все процессы проверки и сообщить их вывод при ошибке.
def stop_process(process):
    if process.poll() is None:
        process.kill()
    return process.communicate(timeout=5)[0]


# EN: Move a group, cut at or after confirmation, and check the receiver's selected lifetime.
# RU: Перенести группу, оборвать на подтверждении либо после него и проверить режим получателя.
def exercise(runtime, first, second, mode, timeout, finish, lose_ack=False):
    for location in (first, second):
        for gate in ("receiver-only", "finish", "pulse", "linger"):
            (location / gate).unlink(missing_ok=True)
        for output in ("active.txt", "worker.txt", "result.txt"):
            (location / output).write_bytes(b"")
    with ExitStack() as stack:
        client, left = (stack.enter_context(x) for x in carriers())
        right, server = (stack.enter_context(x) for x in carriers())
        cut = Event()
        pump = (Thread(target=interrupt, args=(left, right, cut, True), daemon=True) if lose_ack
                else Thread(target=forward, args=(left, right), daemon=True))
        pump.start()
        receiver = stack.enter_context(receive(runtime, second, server, mode))
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, "disconnect.dis"],
            launcher=("--styx-mount-fd", str(client.fileno()), "--"), cwd=first,
            pass_fds=(client.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        client.close()
        try:
            marker(source.process, "disconnect job ready")
            root = source.command("list 0")["pid"]
            stage(source, root, stop_after=timeout)
            if lose_ack:
                await_phase(source, "held")
                require(cut.wait(2), "receiver never sent positive activation confirmation")
                remote, _ = receiver.communicate(timeout=5)
                require(receiver.returncode == 0, remote)
                resume = source.command(f"continue {root}")
                require(resume.get("error") == "source launch decision is pending", str(resume))
                return
            await_phase(source, "waiting")
            require(not source.command(f"status {root}").get("ok"), "source owner did not retire")
            (second / "receiver-only").touch()
            wait_file(second / "active.txt", b"destination running\n", receiver)

            disconnected = time.monotonic()
            left.shutdown(socket.SHUT_RDWR)
            await_phase(source, "uncertain")
            if timeout != 0:
                (second / "pulse").touch()
                wait_file(second / "worker.txt", b"worker ran\n", receiver)
            if finish:
                (second / "finish").touch()
                wait_file(second / "result.txt", b"local application completed\n", receiver)
            remote, _ = receiver.communicate(timeout=5)
            elapsed = time.monotonic() - disconnected
            require(receiver.returncode == 0, remote)
            if not finish:
                require(elapsed >= timeout - 0.1, f"receiver stopped too soon: {elapsed:.3f}s")
                require((second / "result.txt").read_bytes() == b"", "stopped job ran the completion path")
            elif timeout is not None:
                require(elapsed < timeout, "listener retained the timer after the job exited")
            require((first / "result.txt").read_bytes() == b"", "source copy performed local work")
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            local = stop_process(source.process)
            remote = stop_process(receiver)
            raise RuntimeError(f"{mode} / {timeout=} / {finish=}: {error}\n{local}{remote}") from error
        finally:
            source.close()
            if source.process.poll() is None:
                stop_process(source.process)
            pump.join(timeout=3)


# EN: Compile the example and check immediate stop, delayed stop and independent operation in both engines.
# RU: Собрать пример и проверить немедленный выход, задержку и самостоятельную работу в обоих движках.
def main():
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:])
    root = Path(__file__).resolve().parent
    examples = root.parent / "examples"
    with TemporaryDirectory(prefix="disvm-disconnect-") as temporary:
        first, second = (Path(temporary) / name for name in ("source", "receiver"))
        first.mkdir()
        second.mkdir()
        compile_image(compiler, include, root, examples / "live-migration/disconnect.b", first / "disconnect.dis")
        compile_image(compiler, include, root, examples / "remote-scalar/styx-owner.b", second / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            exercise(runtime, first, second, mode, timeout=None, finish=True)
            print(f"PASS {mode}: local executable and new worker after disconnect", flush=True)
            exercise(runtime, first, second, mode, timeout=1, finish=False)
            print(f"PASS {mode}: grace period then all owners retired", flush=True)
            exercise(runtime, first, second, mode, timeout=0, finish=False)
            print(f"PASS {mode}: zero-second stop", flush=True)
            exercise(runtime, first, second, mode, timeout=30, finish=True)
            print(f"PASS {mode}: normal exit during the grace period", flush=True)
            exercise(runtime, first, second, mode, timeout=1, finish=False, lose_ack=True)
            print(f"PASS {mode}: receiver stops after lost confirmation, source stays paused", flush=True)


if __name__ == "__main__":
    main()
