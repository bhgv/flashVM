# Copyright (c) 2026 bhgv
# EN: Preserve original open handles and variables across a mounted DisVM move.
# RU: Сохранять исходные открытые дескрипторы и переменные при переносе из маунта.
from pathlib import Path
import socket
import sqlite3
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_resume import marker
from test_migration_source import step
from test_owner_location import compile_image
from test_retained_debug import require, retained


# EN: Run the real source and receiver, using the existing delegated carrier.
# RU: Запустить источник и получатель через существующее выданное соединение.
def verify(runtime, source_dir, receiver_dir, mode, group=False):
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        client = socket.create_connection(listener.getsockname())
        owner, _ = listener.accept()
    for carrier in (client, owner):
        carrier.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    result = receiver_dir / "provider-result.txt"
    result.write_bytes(b"")
    with client, owner, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(owner.fileno()), "--persistent", "--receive-for-transfer",
         "moved.dis", "--", "--native-spawn", mode, "owner.dis"],
        cwd=receiver_dir, pass_fds=(owner.fileno(),), stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    ) as receiver:
        owner.close()
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, "group.dis" if group else "resources.dis"],
            launcher=("--styx-mount-fd", str(client.fileno()), "--"),
            pass_fds=(client.fileno(),), cwd=source_dir, stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        client.close()
        try:
            marker(source.process, "mounted group ready" if group else "mounted continuation ready")
            pid = source.command("list 0")["pid"]
            if group:
                deadline = time.monotonic() + 5
                ready = {}
                while time.monotonic() < deadline:
                    ready = source.command(f"migration-freeze {pid}")
                    if ready.get("ready"):
                        break
                    time.sleep(0.005)
                require(ready.get("ok") and ready.get("ready"), str(ready))
                require(source.command(f"list {pid}")["pid"] > pid, "second resident is absent")
            else:
                require(source.command(f"pause {pid}").get("ok"), "source pause refused")
                retained(source, pid)
                require(source.command(f"engine {pid} interpreter").get("ok"), "engine switch refused")
                require(step(source, pid)["last_engine"] == 0, "source did not use interpreter")
                frame = source.command(f"migration-frame {pid} 0")
                caller = source.command(f"migration-frame {pid} 1")
                require(frame.get("ok") and caller.get("ok") and frame["instance"] != caller["instance"],
                        str((frame, caller)))
            state = source.command(f"migration-state {pid}")
            require(state.get("ok"), str(state))
            move = source.command(f"migration-move {pid} {state['sequence']} moved.dis")
            require(move.get("ok"), str(move))
            deadline = time.monotonic() + 10
            while source.process.poll() is None and time.monotonic() < deadline:
                try:
                    progress = source.command("migration-progress 0", timeout=1)
                except (RuntimeError, OSError):
                    break
                require(progress.get("ok") and "refused" not in progress["phase"], str(progress))
                if progress["phase"] in ("committing", "completed", "uncertain"):
                    break
                time.sleep(0.01)
            local, err = source.process.communicate(timeout=20)
            remote, _ = receiver.communicate(timeout=10)
            expected = b"shared buffered group\n" if group else b"shared cursor and vars\n"
            require(not source.process.returncode and not receiver.returncode and
                    result.read_bytes() == expected, local + err + remote)
            if not group:
                with sqlite3.connect(source_dir / "vars.db") as variables:
                    counter = variables.execute("SELECT data FROM dvm_files WHERE name = 'counter'").fetchone()
                require(counter == (b"movedvar",), str(counter))
        except (RuntimeError, subprocess.TimeoutExpired) as problem:
            if source.process.poll() is None:
                source.process.kill()
            local, err = source.process.communicate(timeout=5)
            if receiver.poll() is None:
                receiver.kill()
            remote, _ = receiver.communicate(timeout=5)
            raise RuntimeError(f"{problem}\n{local}{err}{remote}") from problem
        finally:
            source.close()
            for process in (source.process, receiver):
                if process.poll() is None:
                    process.kill()
                    process.wait()


# EN/RU: Exercise the same cut with initially interpreted and JIT-enabled source owners.
# Проверить одну границу у источника с интерпретатором и у источника с JIT.
def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    example = root.parent / "examples/live-migration"
    with TemporaryDirectory(prefix="disvm-migration-resources-") as directory:
        work = Path(directory)
        source, receiver = work / "source", work / "receiver"
        source.mkdir()
        receiver.mkdir()
        (source / ".var").mkdir()
        (source / "cursor.txt").write_bytes(b"ABCDE")
        compile_image(compiler, include, root, example / "group.b", source / "group.dis")
        compile_image(compiler, include, root, example / "resources.b", source / "resources.dis", extra=[example])
        compile_image(compiler, include, root, example / "resourcework.b", source / "resourcework.dis", extra=[example])
        compile_image(compiler, include, root, root.parent / "examples/remote-scalar/styx-owner.b",
                      receiver / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            (source / "vars.db").unlink(missing_ok=True)
            verify(runtime, source, receiver, mode)
            print(f"PASS {mode}: cross-module frames, isolated module data, exact FD cursor and exported variable")
            verify(runtime, source, receiver, mode, group=True)
            print(f"PASS {mode}: two resident owners, buffered channel and shared array view")


if __name__ == "__main__":
    main()
