# Copyright (c) 2026 bhgv
# EN: Cut an owned loopback carrier before admission or at its successful confirmation.
# RU: Оборвать свой loopback до запуска либо на его успешном подтверждении.
from contextlib import ExitStack
from pathlib import Path
import re
import selectors
import socket
import subprocess
import sys
from tempfile import TemporaryDirectory
from threading import Event, Thread

from debugger.client import PipeDebugger
from test_migration_cases import await_phase, receive, stage
from test_migration_resources import carriers
from test_migration_resume import marker
from test_owner_location import compile_image
from test_retained_debug import require, retained


# EN: Forward both test streams and cut at the start verb or its successful Rread reply.
# RU: Передавать оба тестовых потока и оборвать на команде запуска либо её успешном ответе Rread.
def interrupt(left, right, cut, confirmation):
    start = b"disvm-transfer-start"
    accepted = re.compile(b"\x0e\x00\x00\x00u..\x03\x00\x00\x00ok\n", re.DOTALL)
    tails = {left: b"", right: b""}
    started = False
    try:
        with selectors.DefaultSelector() as ready:
            ready.register(left, selectors.EVENT_READ, right)
            ready.register(right, selectors.EVENT_READ, left)
            while True:
                for key, _ in ready.select():
                    data = key.fileobj.recv(65536)
                    if not data:
                        return
                    sender = key.fileobj
                    window = tails[sender] + data
                    if sender is left and start in window:
                        if not confirmation:
                            cut.set()
                            return
                        started = True
                    if sender is right and started and accepted.search(window):
                        cut.set()
                        return
                    tails[sender] = window[1 - len(start):]
                    key.data.sendall(data)
    finally:
        for endpoint in (left, right):
            try:
                endpoint.shutdown(socket.SHUT_RDWR)
            except OSError:
                pass


# EN: Check the same cut with and without proof that destination admission occurred.
# RU: Проверить остановку с фактом запуска получателя и без него.
def exercise(runtime, first, second, mode, confirmation):
    result = b"independent descriptor tables\n"
    for path in (first, second):
        (path / "provider-result.txt").write_bytes(b"")
    (first / "proceed").unlink(missing_ok=True)
    (second / "proceed").touch()
    with ExitStack() as stack:
        client, left = (stack.enter_context(x) for x in carriers())
        right, server = (stack.enter_context(x) for x in carriers())
        cut = Event()
        bridge = Thread(target=interrupt, args=(left, right, cut, confirmation), daemon=True)
        bridge.start()
        receiver = stack.enter_context(receive(runtime, second, server, mode))
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, "filetables.dis"],
            launcher=("--styx-mount-fd", str(client.fileno()), "--"), cwd=first,
            pass_fds=(client.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
        )
        client.close()
        try:
            marker(source.process, "detached descriptors ready")
            root = source.command("list 0")["pid"]
            snapshot = stage(source, root)
            await_phase(source, "held" if confirmation else "prepare-refused")
            require(cut.wait(2), "start never reached the fault point")
            require(retained(source, root)["steps"] == snapshot["sequence"], "the original cut changed")
            if confirmation:
                reply = source.command(f"continue {root}")
                require(reply.get("error") == "source launch decision is pending", str(reply))
                require((first / "provider-result.txt").read_bytes() == b"", "sealed source performed guest work")
                return
            (first / "proceed").touch()
            pid = root
            while pid:
                require(source.command(f"continue {pid}").get("ok"), f"owner {pid} could not resume")
                pid = source.command(f"list {pid}")["pid"]
            local, _ = source.process.communicate(timeout=10)
            remote, _ = receiver.communicate(timeout=10)
            require(not source.process.returncode and not receiver.returncode, local + remote)
            require((first / "provider-result.txt").read_bytes() == result, "source did not resume")
            require((second / "provider-result.txt").read_bytes() == b"", "receiver ran a revoked admission")
        finally:
            source.close()
            if source.process.poll() is None:
                source.process.kill()
                source.process.wait(timeout=5)
            bridge.join(timeout=3)


# EN: Compile the ordinary group example and run both supported engines against both cuts.
# RU: Собрать обычный пример группы и проверить оба обрыва в обоих движках.
def main():
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:])
    root = Path(__file__).resolve().parent
    examples = root.parent / "examples"
    with TemporaryDirectory(prefix="move-cut-") as work:
        first, second = Path(work) / "first", Path(work) / "second"
        first.mkdir()
        second.mkdir()
        (first / "parent-input").write_bytes(b"aA")
        (first / "child-input").write_bytes(b"bB")
        compile_image(compiler, include, root, examples / "live-migration/filetables.b", first / "filetables.dis")
        compile_image(compiler, include, root, examples / "remote-scalar/styx-owner.b", second / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            exercise(runtime, first, second, mode, confirmation=False)
            print(f"PASS {mode}: severed activation, original resumes once", flush=True)
            exercise(runtime, first, second, mode, confirmation=True)
            print(f"PASS {mode}: lost positive confirmation, original stays sealed", flush=True)


if __name__ == "__main__":
    main()
