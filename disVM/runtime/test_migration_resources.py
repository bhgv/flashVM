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
from test_migration_source import pause_after_marker, step
from test_owner_location import compile_image
from test_retained_debug import require


# EN: Pair two owned TCP stream ends using the normal low-latency launch carrier.
# RU: Соединить два TCP-конца обычного транспорта запуска.
def carriers(receive_buffer=None):
    with socket.socket() as listener:
        if receive_buffer is not None:
            listener.setsockopt(socket.SOL_SOCKET, socket.SO_RCVBUF, receive_buffer)
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        client = socket.create_connection(listener.getsockname())
        owner, _ = listener.accept()
    for carrier in (client, owner):
        carrier.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
    return client, owner


# EN: Run the real source and receiver, using the existing delegated carrier.
# RU: Запустить источник и получатель через существующее выданное соединение.
def verify(runtime, source_dir, receiver_dir, mode, group=False, network=None, library=None, capabilities=False):
    client, owner = carriers()
    source_dependencies, receiver_dependencies = (), ()
    if library:
        source_dependency, receiver_dependency = library
        source_dependencies = ("--library-bidir-fd", str(source_dependency.fileno()))
        receiver_dependencies = ("--library-bidir-fd", str(receiver_dependency.fileno()))
    fd_options = ("--fd3", str(network.fileno())) if network else ()
    inherited_receiver = (owner.fileno(), *((receiver_dependency.fileno(),) if library else ()))
    inherited_source = (client.fileno(), *((network.fileno(),) if network else ()),
                        *((source_dependency.fileno(),) if library else ()))
    case = "group" if group else "library" if library else "capabilities" if capabilities else "continuation"
    image = {"group": "group.dis", "library": "librarymove.dis", "capabilities": "capmove.dis",
             "continuation": "resources.dis"}[case]
    result = receiver_dir / "provider-result.txt"
    result.write_bytes(b"")
    with client, owner, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(owner.fileno()), "--persistent", "--receive-for-transfer",
         "moved.dis", *receiver_dependencies, "--", "--native-spawn", mode, "owner.dis"],
        cwd=receiver_dir, pass_fds=inherited_receiver, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    ) as receiver:
        owner.close()
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, image],
            launcher=("--styx-mount-fd", str(client.fileno()), *fd_options, *source_dependencies, "--"),
            pass_fds=inherited_source, cwd=source_dir, stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
        )
        client.close()
        try:
            marker(source.process, f"mounted {case} ready")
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
                pause_after_marker(source, pid)
                require(source.command(f"engine {pid} interpreter").get("ok"), "engine switch refused")
                require(step(source, pid)["last_engine"] == 0, "source did not use interpreter")
                frame = source.command(f"migration-frame {pid} 0")
                caller = source.command(f"migration-frame {pid} 1")
                if case == "continuation":
                    require(frame.get("ok") and caller.get("ok") and frame["instance"] != caller["instance"],
                            str((frame, caller)))
            state = source.command(f"migration-state {pid}")
            require(state.get("ok"), str(state))
            move = source.command(f"migration-move {pid} {state['sequence']} moved.dis")
            require(move.get("ok"), str(move))
            # EN/RU: Keep reading the final phase within the existing 30-second source budget.
            # Читать итоговый этап в пределах прежних 30 секунд ожидания источника.
            deadline = time.monotonic() + 30
            phase = ""
            while source.process.poll() is None and time.monotonic() < deadline:
                try:
                    progress = source.command("migration-progress 0", timeout=1)
                except (RuntimeError, OSError):
                    break
                require(progress.get("ok") and "refused" not in progress["phase"], str(progress))
                phase = progress["phase"]
                if phase in ("completed", "destination-failed", "uncertain"):
                    break
                time.sleep(0.01)
            local, err = source.process.communicate(timeout=max(0, deadline - time.monotonic()))
            remote, _ = receiver.communicate(timeout=10)
            expected = {
                "group": b"shared buffered group\n", "library": b"restored remote library\n",
                "capabilities": b"shared typed capability\n", "continuation": b"shared cursor and vars\n",
            }[case]
            actual = result.read_bytes()
            require(phase == "completed" and not source.process.returncode and not receiver.returncode and actual == expected,
                    f"{phase}, source {source.process.returncode}, receiver {receiver.returncode}, result {actual!r}\n"
                    + local + err + remote)
            if case == "continuation":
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


# EN: Provision the ordinary library route independently on both sides of the migration.
# RU: Выдать штатный путь библиотеки на обеих сторонах переноса.
def verify_library(runtime, source, receiver, library, mode):
    first, first_owner = carriers()
    second, second_owner = carriers()
    peers = []
    with first, first_owner, second, second_owner:
        try:
            for connection in (first_owner, second_owner):
                peers.append(subprocess.Popen(
                    [runtime, "--styx-library-serve-fd", str(connection.fileno()),
                     "--export", "move.dis", "libraryowner.dis", "compute", "--",
                     "--native-spawn", mode, "scalarowner.dis"],
                    cwd=library, pass_fds=(connection.fileno(),), stdout=subprocess.PIPE,
                    stderr=subprocess.STDOUT, text=True,
                ))
                connection.close()
            verify(runtime, source, receiver, mode, library=(first, second))
            first.close()
            second.close()
            for peer in peers:
                output, _ = peer.communicate(timeout=10)
                require(not peer.returncode, output)
        finally:
            for peer in peers:
                if peer.poll() is None:
                    peer.kill()
                    peer.wait()


# EN: Retain both directions of the same connected stream across source retirement.
# RU: Сохранить оба направления прежнего потока после завершения источника.
def verify_socket(runtime, source, receiver, mode, capabilities=False):
    socket_fd, remote = carriers()
    with socket_fd, remote:
        remote.sendall(b"ABCD")
        verify(runtime, source, receiver, mode, network=socket_fd, capabilities=capabilities)
        remote.settimeout(3)
        with remote.makefile("rb") as replies:
            require(replies.read(2) == b"OK", "original TCP peer received no continuation reply")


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
        (receiver / "proceed").touch()
        library = work / "library"
        library.mkdir()
        scalar = root.parent / "examples/remote-scalar"
        compile_image(compiler, include, root, example / "librarymove.b", source / "librarymove.dis", extra=[scalar])
        compile_image(compiler, include, root, example / "libraryowner.b", library / "libraryowner.dis", extra=[scalar])
        compile_image(compiler, include, root, root.parent / "limbo/scalarowner.b", library / "scalarowner.dis")
        (source / ".var").mkdir()
        (source / ".vfs").mkdir()
        (source / "cursor.txt").write_bytes(b"ABCDE")
        compile_image(compiler, include, root, example / "group.b", source / "group.dis")
        compile_image(compiler, include, root, example / "resources.b", source / "resources.dis", extra=[example])
        compile_image(compiler, include, root, example / "resourcework.b", source / "resourcework.dis", extra=[example])
        compile_image(compiler, include, root, example / "capmove.b", source / "capmove.dis")
        compile_image(compiler, include, root, root.parent / "limbo/terminal.b", source / "terminal.dis")
        compile_image(compiler, include, root, root.parent / "examples/remote-scalar/styx-owner.b",
                      receiver / "owner.dis")
        for mode in ("--jit", "--no-jit"):
            (source / "vars.db").unlink(missing_ok=True)
            verify(runtime, source, receiver, mode)
            print(f"PASS {mode}: cross-module frames, isolated module data, exact FD cursor and exported variable")
            verify(runtime, source, receiver, mode, group=True)
            print(f"PASS {mode}: two stable PIDs, buffered channel and shared array view")
            (source / "vars.db").unlink(missing_ok=True)
            verify_socket(runtime, source, receiver, mode)
            print(f"PASS {mode}: original connected TCP socket used after source retirement")
            verify_library(runtime, source, receiver, library, mode)
            print(f"PASS {mode}: exact interface rebound through the destination's ordinary Styx library mount")
            verify_socket(runtime, source, receiver, mode, capabilities=True)
            print(f"PASS {mode}: typed Styx integer alias and duplex Terminal.Session")


if __name__ == "__main__":
    main()
