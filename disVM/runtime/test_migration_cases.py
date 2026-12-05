# Copyright (c) 2026 bhgv
# EN: Exercise retained handlers and per-owner descriptor tables.
# RU: Проверить удержанные обработчики и таблицы дескрипторов владельцев.
from contextlib import contextmanager
from pathlib import Path
import subprocess
import sys
import time
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_resources import carriers
from test_migration_resume import marker
from test_owner_location import compile_image
from test_retained_debug import require, retained


# EN: Wait for the acknowledged boundary, capture it, and submit a move with its optional timeout.
# RU: Дождаться подтверждённой границы, снять её и отправить перенос с необязательным таймаутом.
def stage(source, pid, name="moved.dis", stop_after=None):
    deadline = time.monotonic() + 8
    while time.monotonic() < deadline:
        freeze = source.command(f"migration-freeze {pid}")
        require(freeze.get("ok"), str(freeze))
        if freeze["ready"]:
            break
        time.sleep(0.005)
    else:
        raise RuntimeError(f"owner {pid} did not reach a transferable boundary")
    snapshot = source.command(f"migration-state {pid}")
    require(snapshot.get("ok"), str(snapshot))
    command = f"migration-move {pid} {snapshot['sequence']} {name}"
    if stop_after is not None:
        command += f" {stop_after}"
    delivery = source.command(command)
    require(delivery.get("ok"), str(delivery))
    return snapshot


# EN: Await one of the requested phases, surfacing definitive refusal immediately.
# RU: Дождаться одного из заданных этапов, сразу сообщить об окончательном отказе.
def await_phase(source, *allowed):
    deadline = time.monotonic() + 20
    while time.monotonic() < deadline:
        result = source.command("migration-progress 0")
        require(result.get("ok"), str(result))
        phase = result["phase"]
        if phase in allowed:
            return phase
        require(not phase.endswith("refused") and phase not in ("held", "destination-failed", "uncertain"),
                phase)
        time.sleep(0.01)
    raise RuntimeError(f"migration remained in {phase}")


# EN: Own the delegated destination, its working directory and its error stream.
# RU: Владеть получателем, его рабочим каталогом и потоком диагностики.
@contextmanager
def receive(runtime, directory, carrier, mode, extra=(), vm=(), pass_fds=()):
    process = subprocess.Popen(
        [runtime, "--styx-serve-fd", str(carrier.fileno()), "--persistent", "--receive-for-transfer",
         "moved.dis", *extra, "--", "--native-spawn", mode, *vm, "owner.dis"],
        cwd=directory, pass_fds=(carrier.fileno(), *pass_fds), stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    )
    carrier.close()
    try:
        yield process
    finally:
        if process.poll() is None:
            process.kill()
        process.wait(timeout=5)


# EN: Verify one real two-process case from first source output through destination exit.
# RU: Проверить сценарий двух процессов от первого сообщения до завершения получателя.
def verify(runtime, source_dir, receiver_dir, mode, image, ready, expected, exception=False, library=None):
    result = receiver_dir / "provider-result.txt"
    result.write_bytes(b"")
    client, server = carriers()
    with client, server, receive(runtime, receiver_dir, server, mode) as receiver:
        primary = library if library is not None else client
        route = ("--at", "/transport", "--library-bidir-fd", str(client.fileno()),
                 "--library-at", "/transfer", "--migration-at", "/transfer") if library is not None else ()
        source = PipeDebugger(
            runtime, ["--native-spawn", "--migration-source", mode, image],
            launcher=("--styx-mount-fd", str(primary.fileno()), *route, "--"), cwd=source_dir,
            pass_fds=tuple({primary.fileno(), client.fileno()}), stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT, text=True,
        )
        client.close()
        if library is not None:
            library.close()
        try:
            if exception:
                # EN: The debugger initially retains the original throw. Resume through its handler.
                # RU: Отладчик сначала удерживает исходное исключение. Возобновить через обработчик.
                pid = 1
                fault = retained(source, pid, "faulted")
                require("local exception 42" in fault["error"], str(fault))
                require(source.command(f"continue {pid}").get("ok"), "handler did not resume")
            marker(source.process, ready)
            stage(source, source.command("list 0")["pid"])
            await_phase(source, "completed")
            local, _ = source.process.communicate(timeout=10)
            remote, _ = receiver.communicate(timeout=10)
            require(not source.process.returncode and not receiver.returncode, local + remote)
            require(result.read_bytes() == expected, repr(result.read_bytes()))
        except (RuntimeError, OSError, subprocess.TimeoutExpired) as error:
            for process in (source.process, receiver):
                if process.poll() is None:
                    process.kill()
            local, _ = source.process.communicate(timeout=5)
            remote, _ = receiver.communicate(timeout=5)
            raise RuntimeError(f"{mode} / {image}: {error} (source {source.process.returncode}, "
                               f"receiver {receiver.returncode})\n{local}{remote}") from error
        finally:
            source.close()
            if source.process.poll() is None:
                source.process.kill()
                source.process.wait(timeout=5)


# EN: Serve the original provider on an independent carrier throughout the move.
# RU: Обслуживать исходного провайдера на отдельном соединении весь перенос.
def verify_proxy(runtime, source, receiver, provider, mode):
    client, server = carriers()
    with client, server, subprocess.Popen(
        [runtime, "--styx-library-serve-fd", str(server.fileno()), "--export",
         "channel-lifetime.dis", "channel-lifetime.dis", "buffered", "--",
         "--native-spawn", mode, "dispatcher.dis"], cwd=provider,
        pass_fds=(server.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    ) as library:
        server.close()
        try:
            verify(runtime, source, receiver, mode, "proxy-move.dis", "remote channel ready",
                   b"same provider channel\n", library=client)
            output, _ = library.communicate(timeout=10)
            require(not library.returncode, output)
        finally:
            if library.poll() is None:
                library.kill()
                library.wait(timeout=5)


# EN: Compile the examples and exercise the real hosted transport in both engines.
# RU: Собрать примеры и проверить настоящий хостовый транспорт в обоих движках.
def main():
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:])
    root = Path(__file__).resolve().parent
    examples = root.parent / "examples"
    with TemporaryDirectory(prefix="disvm-move-cases-") as work:
        source, receiver, provider = (Path(work) / name for name in ("source", "receiver", "provider"))
        for directory in (source, receiver, provider):
            directory.mkdir()
        (receiver / "proceed").touch()
        (source / "parent-input").write_bytes(b"aA")
        (source / "child-input").write_bytes(b"bB")
        compile_image(compiler, include, root, examples / "remote-scalar/styx-owner.b", receiver / "owner.dis")
        for basename in ("handler-move", "filetables"):
            compile_image(compiler, include, root, examples / f"live-migration/{basename}.b",
                          source / f"{basename}.dis")
        scalar = examples / "remote-scalar"
        compile_image(compiler, include, root, examples / "live-migration/proxy-move.b", source / "proxy-move.dis",
                      extra=[scalar])
        compile_image(compiler, include, root, scalar / "styx-channel-lifetime-owner.b",
                      provider / "channel-lifetime.dis", extra=[scalar])
        compile_image(compiler, include, root, root.parent / "limbo/scalarowner.b", provider / "dispatcher.dis")
        for mode in ("--jit", "--no-jit"):
            verify(runtime, source, receiver, mode, "handler-move.dis", "exception handler ready",
                   b"local exception 42\n", exception=True)
            print(f"PASS {mode}: retained caught exception and its exact stack", flush=True)
            verify(runtime, source, receiver, mode, "filetables.dis", "detached descriptors ready",
                   b"independent descriptor tables\n")
            print(f"PASS {mode}: independent descriptor tables and exact open cursors", flush=True)
            verify_proxy(runtime, source, receiver, provider, mode)
            print(f"PASS {mode}: returned remote channel, alias and preserved provider queue", flush=True)


if __name__ == "__main__":
    main()
