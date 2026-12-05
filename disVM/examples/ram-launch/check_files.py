# Copyright (c) 2026 bhgv
# EN: Exercise native C, Limbo and sh uploads in two separate real DisVM namespaces.
# RU: Проверить загрузку из C, Limbo и sh в двух отдельных пространствах реальной DisVM.
from pathlib import Path
from shutil import copy2, copytree
import subprocess
import sys
from tempfile import TemporaryDirectory

from check import carriers


# EN: Compile all sources with the matching compiler, including the receiver's normal library interface.
# RU: Собрать исходники тем же компилятором, включая обычный интерфейс библиотеки получателя.
def prepare(compiler, runtime, root):
    source = Path(__file__).resolve().parent
    disvm = source.parents[1]
    caller, receiver = root / "caller", root / "receiver"
    caller.mkdir()
    receiver.mkdir()
    (caller / ".vfs").mkdir()
    copytree(runtime.parent / "shell", caller / "shell")
    for module in (runtime.parent / "shell/lib").glob("*.dis"):
        if module.name != "styxupload.dis":
            copy2(module, caller / module.name)
    for module, destination in (
        (source / "ram-library.b", caller / "sample.dis"),
        (source / "ram-files-caller.b", caller / "caller.dis"),
        (source / "use-ram-files.b", receiver / "inspect.dis"),
        (disvm / "examples/remote-scalar/styx-owner.b", receiver / "owner.dis"),
    ):
        subprocess.run(
            [compiler, "-I", disvm / "upstream/module", "-I", disvm / "module", "-I", source,
             "-o", destination, module], check=True,
        )
    (caller / "large.bin").write_bytes(b"X" * (9 * 1024 * 1024) + b"\xfe")
    (caller / "small.bin").write_bytes(b"\x00\xffQ\x00")
    (receiver / "provider-only.txt").write_bytes(b"40")
    return caller, receiver


# EN: Give each POSIX process one TCP end. Check whole reception and that no files were created on disk.
# RU: Передать каждому процессу конец TCP. Проверить приём и отсутствие новых файлов на диске.
def verify(runtime, mode, caller, receiver):
    dial, listen = carriers()
    before = sorted(path.relative_to(receiver) for path in receiver.rglob("*"))
    with dial, listen, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(listen.fileno()), "--persistent", "--receive-files", "/ram",
         "--execute-as", "inspect.dis", "inspect.dis", "--", "--native-spawn", mode, "owner.dis"],
        cwd=receiver, pass_fds=(listen.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
    ) as server:
        listen.close()
        try:
            result = subprocess.run(
                [runtime, "--styx-mount-fd", str(dial.fileno()), "--upload-file", "sample.dis", "sample.dis",
                 "--", "--native-spawn", mode, "caller.dis"],
                cwd=caller, pass_fds=(dial.fileno(),), capture_output=True, text=True, timeout=30,
            )
            dial.close()
            remote, _ = server.communicate(timeout=10)
        finally:
            if server.poll() is None:
                server.kill()
        if (result.returncode or server.returncode or
                "PASS receiving VM linked a RAM library and read ordinary files" not in result.stdout or
                sorted(path.relative_to(receiver) for path in receiver.rglob("*")) != before):
            raise RuntimeError(f"{mode}\n{result.stdout}{result.stderr}{remote}")
    print(f"PASS {mode}: ordinary RAM library, binary and empty uploads, exclusive retries and no disk files")


# EN: Use the packaged runtime and native compiler to test the supported execution modes.
# RU: Проверить поддерживаемые режимы исполнения пакетным runtime и нативным компилятором.
def main():
    runtime, compiler = (Path(arg).resolve() for arg in sys.argv[1:])
    direct = subprocess.run(
        [runtime, "--styx-serve-tcp", "127.0.0.1", "0", "--persistent", "--receive-files", "/ram",
         "--", "owner.dis"],
        capture_output=True, text=True, timeout=5,
    )
    if direct.returncode != 2:
        raise RuntimeError("RAM file upload was enabled on a direct TCP listener")
    with TemporaryDirectory(prefix="disvm-ram-files-") as directory:
        caller, receiver = prepare(compiler, runtime, Path(directory))
        for mode in ("--no-jit", "--jit"):
            verify(runtime, mode, caller, receiver)


if __name__ == "__main__":
    main()
