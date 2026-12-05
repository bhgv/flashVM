# Copyright (c) 2026 bhgv
# EN: Transfer live interpreted state over real Styx through separate DisVM processes.
# RU: Перенести живое состояние Dis по Styx между независимыми процессами DisVM.
import os
from pathlib import Path
import select
import socket
import subprocess
import sys
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_source import step
from test_owner_location import compile_image
from test_retained_debug import require, retained


# EN/RU: Require a marker without an unbounded pipe wait. / Проверить маркер с ограниченным ожиданием.
def marker(process, expected, timeout=10):
    require(select.select([process.stdout], [], [], timeout)[0], expected)
    actual = process.stdout.readline()
    require(actual.strip() == expected, f"expected {expected!r}, got {actual!r}")


# EN/RU: Save one coherent snapshot into an anonymous in-memory file. / Сохранить цельный снимок в анонимный файл RAM.
def capture(session, pid, output):
    for _ in range(32):
        reply = session.command(f"migration-state {pid}")
        if reply.get("ok"):
            break
        require(reply.get("error") == "source needs a complete local Dis stack", str(reply))
        step(session, pid)
    require(reply.get("ok"), str(reply))
    for offset in range(0, reply["bytes"], 1024):
        count = min(1024, reply["bytes"] - offset)
        part = session.command(f"migration-state {pid} {offset} {count}")
        require(part.get("ok") and part["sequence"] == reply["sequence"], str(part))
        content = bytes.fromhex(part["hex"])
        require(len(content) == count, str(part))
        output.write(content)
    return reply


# EN: Stage and acknowledge, retire the source, then let the same caller activate.
# RU: Подготовить и получить подтверждение, завершить источник, затем запустить от того же вызывающего.
def transfer(runtime, work, mode, source, pid, snapshot, captured, corrupt=False):
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        client = socket.create_connection(listener.getsockname())
        owner, _ = listener.accept()
    for carrier in (client, owner):
        carrier.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    owner_root = work / "owner"
    result = owner_root / "provider-result.txt"
    result.write_bytes(b"")
    before = sorted(path.name for path in owner_root.iterdir())
    with client, owner, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(owner.fileno()), "--persistent", "--receive-for-transfer",
         "continuation.dis", "--", "--native-spawn", mode, "owner.dis"],
        cwd=owner_root, pass_fds=(owner.fileno(),), stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    ) as receiver:
        owner.close()
        with subprocess.Popen(
            [runtime, "--styx-mount-fd", str(client.fileno()), "--upload",
             f"/proc/self/fd/{snapshot.fileno()}", "continuation.dis", "--",
             "--native-spawn", mode, "activate.dis"],
            cwd=work, pass_fds=(client.fileno(), snapshot.fileno()), stdin=subprocess.PIPE,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        ) as sender:
            client.close()
            try:
                if corrupt:
                    stdout, stderr = sender.communicate(timeout=10)
                    remote, _ = receiver.communicate(timeout=10)
                    require(sender.returncode and "receiver refused continuation preparation" in stdout + stderr and
                            not result.read_bytes(), stdout + stderr + remote)
                    require(retained(source, pid)["steps"] == captured["sequence"], "rejected snapshot changed source")
                    return
                marker(sender, "transfer receiver prepared", timeout=45)
                require(not select.select([receiver.stdout], [], [], 0.1)[0] and not result.read_bytes(),
                        "receiver executed during prepare")
                require(retained(source, pid)["steps"] == captured["sequence"], "source advanced during prepare")
                sequence = captured["sequence"]
                require(not source.command(f"migration-retire {pid} {sequence + 1}").get("ok"),
                        "stale snapshot retired source")
                require(source.command(f"migration-retire {pid} {sequence}").get("ok"), "source termination refused")
                local, diagnostics = source.process.communicate(timeout=10)
                require(not source.process.returncode and "transfer resumed" not in local, local + diagnostics)
                stdout, stderr = sender.communicate("c", timeout=15)
                remote, _ = receiver.communicate(timeout=10)
                output = stdout + stderr + remote
                require(not sender.returncode and not receiver.returncode, output)
                require(result.read_text() == "transfer resumed данные λ 300920\n" and
                        "transfer continuation ready" not in output and
                        "transfer receiver committed once" in stdout, output)
                require(sorted(path.name for path in owner_root.iterdir()) == before, "receiver wrote new files")
            finally:
                for process in (sender, receiver):
                    if process.poll() is None:
                        process.kill()


# EN/RU: Exercise the same cut with initially interpreted and JIT-enabled source owners.
# Проверить одну границу у источника с интерпретатором и у источника с JIT.
def verify(runtime, work, mode, image):
    source = PipeDebugger(runtime, ["--native-spawn", "--migration-source", mode, image],
                          stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, cwd=work)
    try:
        marker(source.process, "transfer continuation ready")
        pid = source.command("list 0")["pid"]
        require(source.command(f"pause {pid}").get("ok"), "source pause refused")
        retained(source, pid)
        require(source.command(f"engine {pid} interpreter").get("ok"), "engine switch refused")
        require(step(source, pid)["last_engine"] == 0, "source did not use interpreter")
        image.unlink()
        with os.fdopen(os.memfd_create("disvm-continuation"), "wb") as snapshot:
            captured = capture(source, pid, snapshot)
            snapshot.flush()
            require(captured["bytes"] > 9 * 1024 * 1024, "large capture was truncated")
            require(source.command(f"migration-frame {pid} 1").get("ok"), "source callee missing")
            if mode == "--no-jit":
                with os.fdopen(os.memfd_create("disvm-truncated-continuation"), "wb") as malformed:
                    malformed.write(os.pread(snapshot.fileno(), 64, 0))
                    malformed.flush()
                    transfer(runtime, work, mode, source, pid, malformed, captured, corrupt=True)
            transfer(runtime, work, mode, source, pid, snapshot, captured)
    finally:
        source.close()
        if source.process.poll() is None:
            source.process.kill()
            source.process.wait()
    print(f"PASS {mode}: retained stack, caller return, managed alias and one RAM-only activation")


# EN/RU: Compile all original Dis inputs and run the actual transfer. / Собрать исходные Dis и выполнить перенос.
def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    example = root.parent / "examples/live-migration"
    with TemporaryDirectory(prefix="disvm-migration-resume-") as directory:
        work = Path(directory)
        (work / "owner").mkdir()
        (work / ".vfs").mkdir()
        compile_image(compiler, include, root, example / "activate.b", work / "activate.dis")
        compile_image(compiler, include, root, root.parent / "examples/remote-scalar/styx-owner.b",
                      work / "owner/owner.dis")
        for mode in ("--jit", "--no-jit"):
            image = work / "resume.dis"
            compile_image(compiler, include, root, example / "resume.b", image)
            verify(runtime, work, mode, image)


if __name__ == "__main__":
    main()
