# Copyright (c) 2026 bhgv
# EN: Exercise both sides of the channel-delivery cut between real DisVM processes.
# RU: Проверить оба порядка границы передачи канала между реальными процессами DisVM.
from pathlib import Path
from contextlib import contextmanager
import socket
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_resources import carriers
from test_migration_resume import marker
from test_owner_location import compile_image
from test_retained_debug import require, retained

WAIT_OPS = (25, 1, 24, 24)  # Original Dis RECV, ALT and both SEND waiters.
WRITE_BYTES = 65536  # One authoritative Sys.write fragment in the Limbo backpressure fixture.


# EN: Observe that all child owners have executed their blocking opcode.
# RU: Проверить, что все дочерние владельцы исполнили блокирующую инструкцию.
def wait_children(source, root, opcodes):
    child = root
    deadline = time.monotonic() + 5
    for opcode in opcodes:
        following = 0
        while time.monotonic() < deadline:
            following = source.command(f"list {child}")["pid"]
            if following and (opcode is None or source.command(f"status {following}").get("opcode") == opcode):
                break
            time.sleep(0.005)
        else:
            raise RuntimeError(f"resident after {child} never reached opcode {opcode}")
        child = following


# EN: Freeze one group, require a coherent snapshot, and observe source-owned completion.
# RU: Остановить группу, получить согласованный снимок и дождаться результата от источника.
def move(source, pid, name="waits.dis"):
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        freeze = source.command(f"migration-freeze {pid}")
        require(freeze.get("ok"), str(freeze))
        if freeze["ready"]:
            break
        time.sleep(0.005)
    else:
        raise RuntimeError("waiting job did not reach a transferable boundary")
    snapshot = source.command(f"migration-state {pid}")
    require(snapshot.get("ok"), str(snapshot))
    delivery = source.command(f"migration-move {pid} {snapshot['sequence']} {name}")
    require(delivery.get("ok"), str(delivery))
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        progress = source.command("migration-progress 0")
        require(progress.get("ok"), str(progress))
        phase = progress["phase"]
        if phase == "completed":
            return
        require(not phase.endswith("refused") and phase not in ("destination-failed", "uncertain"), phase)
        time.sleep(0.01)
    raise RuntimeError("waiting job did not finish on the peer")


# EN: Supply a mounted source and persistent receiver. The optional stream is source stdin.
# RU: Запустить источник с маунтом и постоянного получателя. Дополнительный поток служит stdin источника.
@contextmanager
def mounted(runtime, source_dir, receiver_dir, mode, image, network=None):
    client, server = carriers()
    result = receiver_dir / "provider-result.txt"
    result.write_bytes(b"")
    with client, server, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(server.fileno()), "--persistent", "--receive-for-transfer", "waits.dis",
         "--", "--native-spawn", mode, "owner.dis"],
        cwd=receiver_dir, pass_fds=(server.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    ) as receiver:
        server.close()
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, image],
            launcher=("--styx-mount-fd", str(client.fileno()), "--"), cwd=source_dir,
            pass_fds=(client.fileno(),), stdin=network if network else subprocess.DEVNULL,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        client.close()
        try:
            yield source
            local, errors = source.process.communicate(timeout=10)
            remote, _ = receiver.communicate(timeout=10)
            require(not source.process.returncode and not receiver.returncode and result.read_bytes() == b"exact local waits\n",
                    local + errors + remote)
        except (RuntimeError, subprocess.TimeoutExpired) as problem:
            for process in (source.process, receiver):
                if process.poll() is None:
                    process.kill()
            local, errors = source.process.communicate(timeout=5)
            remote, _ = receiver.communicate(timeout=5)
            raise RuntimeError(f"{mode} / {image}: {problem} "
                               f"(source {source.process.returncode}, receiver {receiver.returncode})\n"
                               f"{local}{errors}{remote}") from problem
        finally:
            source.close()


# EN: Observe a blocked or already delivered local channel message before moving the same job.
# RU: Наблюдать ожидающее либо уже доставленное сообщение до переноса той же задачи.
def verify(runtime, source_dir, receiver_dir, mode, order):
    permission = source_dir / "deliver"
    permission.unlink(missing_ok=True)
    second = source_dir / "second"
    second.unlink(missing_ok=True)
    with mounted(runtime, source_dir, receiver_dir, mode, "channelwait.dis") as source:
        marker(source.process, "waiting job started")
        pid = source.command("list 0")["pid"]
        wait_children(source, pid, (25, 1, None, 24))
        second.touch()
        wait_children(source, pid, WAIT_OPS)
        if order == "delivered":
            permission.touch()
            wait_children(source, pid, (24, 24, 24, 24))
        elif order == "racing":
            permission.touch()
        else:
            child = source.command(f"list {pid}")["pid"]
            require(source.command(f"pause {child}").get("ok"), "idle pause refused")
            retained(source, child)
            require(not source.command(f"engine {child} interpreter").get("ok"),
                    "the receive had already reached an instruction boundary")
        move(source, pid)


# EN: Require an unchanged native invocation and its held register publication during a freeze request.
# RU: Дождаться активного нативного вызова и его публикации регистров при запросе остановки.
def freeze_native_call(source, pid):
    previous = -1
    deadline = time.monotonic() + 5
    while time.monotonic() < deadline:
        status = source.command(f"status {pid}")
        if status["opcode"] == 9 and status["steps"] == previous:
            break
        previous = status["steps"]
        time.sleep(0.01)
    else:
        raise RuntimeError(f"source did not enter its native call: {status}")
    freeze = source.command(f"migration-freeze {pid}")
    require(freeze.get("ok") and not freeze["ready"], "native call was not outstanding at the cut")
    retained(source, pid)


# EN: Release a pending read or a write under backpressure after the freeze request.
# RU: Завершить ожидающее чтение или запись под обратным давлением после запроса остановки.
def verify_native_io(runtime, source_dir, receiver_dir, mode, writing=False):
    control = source_dir / "write-mode"
    if writing:
        control.touch()
    else:
        control.unlink(missing_ok=True)
    network, peer = carriers(receive_buffer=4096 if writing else None)
    with network, peer, peer.makefile("rb") as replies:
        network.setsockopt(socket.SOL_SOCKET, socket.SO_SNDBUF, 4096)
        peer.settimeout(5)
        with mounted(runtime, source_dir, receiver_dir, mode, "nativewait.dis", network) as source:
            marker(source.process, "waiting on native write" if writing else "waiting on native read")
            pid = source.command("list 0")["pid"]
            if writing:
                require(replies.read(1) == b"\0", "the native write did not commit a prefix")
            freeze_native_call(source, pid)
            if writing:
                require(replies.read(WRITE_BYTES - 1) == bytes(WRITE_BYTES - 1), "native write lost its committed prefix")
            else:
                peer.sendall(b"ABCD")
            move(source, pid)
        expected = b"END" if writing else b"ABCD"
        require(replies.read(len(expected)) == expected, "the original TCP peer received a repeated or missing transfer")


# EN: Provision temporary task images and exercise each completion order in both engines.
# RU: Подготовить временные образы и проверить каждый порядок завершения в обоих движках.
def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="disvm-move-waits-") as directory:
        source, receiver = (Path(directory) / name for name in ("source", "receiver"))
        source.mkdir()
        receiver.mkdir()
        (receiver / "deliver").touch()
        (receiver / "finish").touch()
        compile_image(compiler, include, root, root.parent / "examples/live-migration/channelwait.b",
                      source / "channelwait.dis")
        compile_image(compiler, include, root, root.parent / "examples/live-migration/nativewait.b",
                      source / "nativewait.dis")
        compile_image(compiler, include, root, root.parent / "examples/remote-scalar/styx-owner.b",
                      receiver / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            for order in ("waiting", "delivered", "racing"):
                verify(runtime, source, receiver, mode, order)
                print(f"PASS {mode}: local recv, send and alt with {order} delivery")
            verify_native_io(runtime, source, receiver, mode)
            print(f"PASS {mode}: pending native read finished across the freeze request")
            verify_native_io(runtime, source, receiver, mode, writing=True)
            print(f"PASS {mode}: native write finished once and the destination wrote the next record")


if __name__ == "__main__":
    main()
