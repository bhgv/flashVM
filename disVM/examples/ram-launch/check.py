# Copyright (c) 2026 bhgv
# EN: Transfer and run a RAM image between separate DisVM processes over TCP.
# RU: Передать и запустить образ RAM между отдельными процессами DisVM по TCP.
from pathlib import Path
import socket
import subprocess
import sys
import tempfile


def carriers():
    """Return two owned descriptors connected over TCP loopback."""
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        caller = socket.create_connection(listener.getsockname())
        try:
            owner, _ = listener.accept()
        except BaseException:
            caller.close()
            raise
        return caller, owner


def run_pair(runtime, mode, owner_dir, caller_dir):
    """Run the uploaded image twice, then run a second slot after an interrupted upload."""
    caller, owner = carriers()
    before = sorted(path.name for path in owner_dir.iterdir())
    counter = owner_dir / "provider-only.txt"
    counter.write_bytes(b"owner RAM0")
    with caller, owner, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(owner.fileno()), "--persistent",
         "--receive-as", "job.dis", "--receive-as", "retry.dis",
         "--", "--native-spawn", mode, "owner.dis"],
        cwd=owner_dir, pass_fds=(owner.fileno(),), stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    ) as server:
        owner.close()
        try:
            result = subprocess.run(
                [runtime, "--styx-mount-fd", str(caller.fileno()), "--upload", "job.dis",
                 "job.dis", "--", "--native-spawn", mode, "caller.dis"],
                cwd=caller_dir, pass_fds=(caller.fileno(),), capture_output=True, text=True, timeout=30,
            )
            caller.close()
            output, _ = server.communicate(timeout=10)
        finally:
            if server.poll() is None:
                server.kill()
        if (result.returncode or server.returncode or
                "PASS ordinary VFS run of the uploaded image" not in result.stdout or
                counter.read_bytes() != b"owner RAM3" or
                sorted(path.name for path in owner_dir.iterdir()) != before):
            raise RuntimeError(result.stdout + result.stderr + output)
    print(f"PASS {mode}: remote VFS RAM image, execution and access to owner resources")


def main():
    runtime, compiler = (Path(arg).resolve() for arg in sys.argv[1:])
    example = Path(__file__).resolve().parent
    disvm = example.parents[1]
    with tempfile.TemporaryDirectory(prefix="disvm-ram-launch-") as directory:
        root = Path(directory)
        owner, caller = root / "owner", root / "caller"
        owner.mkdir()
        caller.mkdir()
        (caller / ".vfs").mkdir()
        (owner / "provider-only.txt").touch()
        for source, output in (
            (example / "job.b", caller / "job.dis"),
            (example / "caller.b", caller / "caller.dis"),
            (disvm / "limbo/vfsctl.b", caller / "vfsctl.dis"),
            (disvm / "examples/remote-scalar/styx-owner.b", owner / "owner.dis"),
        ):
            subprocess.run([compiler, "-I", disvm / "upstream/module", "-I", disvm / "module",
                            "-o", output, source], check=True)
        refused = subprocess.run(
            [runtime, "--styx-serve-tcp", "127.0.0.1", "0", "--persistent",
             "--receive-as", "job.dis", "--", "owner.dis"],
            cwd=owner, capture_output=True, timeout=5,
        )
        if refused.returncode != 2:
            raise RuntimeError("an upload reservation was accepted on a direct TCP listener")
        for mode in ("--no-jit", "--jit"):
            run_pair(runtime, mode, owner, caller)


if __name__ == "__main__":
    main()
