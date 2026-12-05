# Copyright (c) 2026 bhgv
# EN: Exercise retained original code and interpreter-only dispatch in real DisVM.
# RU: Проверить удержанный исходный код и интерпретатор в реальном DisVM.
from pathlib import Path
import select
import socket
import subprocess
import sys
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_owner_location import compile_image
from test_retained_debug import require, retained


def step(session, pid):
    """Execute one original instruction and observe the next retained boundary."""
    require(session.command(f"step {pid}").get("ok"), "step refused")
    return retained(session, pid)


def stage(runtime, work, image_bytes, mode):
    """Use the ordinary RAM transport to install code without running its initializer."""
    captured = work / "captured.dis"
    captured.write_bytes(image_bytes)
    owner_root = work / "owner"
    with socket.socket() as listener:
        listener.bind(("127.0.0.1", 0))
        listener.listen()
        client = socket.create_connection(listener.getsockname())
        owner, _ = listener.accept()
    before = sorted(path.name for path in owner_root.iterdir())
    with client, owner, subprocess.Popen(
        [runtime, "--styx-serve-fd", str(owner.fileno()), "--persistent", "--receive-for-transfer",
         "source.dis", "--", "--native-spawn", mode, "owner.dis"],
        cwd=owner_root, pass_fds=(owner.fileno(),), stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True,
    ) as receiver:
        owner.close()
        try:
            result = subprocess.run(
                [runtime, "--styx-mount-fd", str(client.fileno()), "--upload", captured, "source.dis",
                 "--", "--native-spawn", mode, "stage.dis"],
                cwd=work, pass_fds=(client.fileno(),), capture_output=True, text=True, timeout=15,
            )
            client.close()
            remote, _ = receiver.communicate(timeout=10)
            require(not result.returncode and not receiver.returncode and
                    "transfer receiver retained code" in result.stdout and
                    "transfer-source ready" not in result.stdout + remote and
                    sorted(path.name for path in owner_root.iterdir()) == before,
                    result.stdout + result.stderr + remote)
        finally:
            if receiver.poll() is None:
                receiver.kill()


def verify(runtime, image, mode):
    """Check that the extracted bytes come from the resident, even after unlink."""
    disk = image.read_bytes()
    session = PipeDebugger(
        runtime, ["--native-spawn", "--migration-source", "--stats", mode, image],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True, cwd=image.parent,
    )
    process = session.process
    try:
        require(select.select([process.stdout], [], [], 5)[0], "guest did not load")
        require(process.stdout.readline().strip() == "transfer-source ready", "guest output missing")
        pid = session.command("list 0")["pid"]
        require(pid > 0, "source owner missing")
        require(not session.command(f"engine {pid} interpreter").get("ok"), "live engine change accepted")
        require(session.command(f"pause {pid}").get("ok"), "pause refused")
        stopped = retained(session, pid)
        require(stopped["engine"] == "auto", "source started with an altered engine")
        require(not session.command(f"migration-frame {pid} 0").get("ok"), "auto mode exposed a migration image")
        initial = [step(session, pid) for _ in range(18)]
        if mode == "--jit":
            require(any(row["last_engine"] == 1 for row in initial), "JIT path never ran before switch")

        require(session.command(f"engine {pid} interpreter").get("ok"), "switch failed")
        frozen = retained(session, pid)
        require(frozen["steps"] == initial[-1]["steps"] and frozen["pc"] == initial[-1]["pc"],
                "switch advanced the source")
        require(frozen["engine"] == "interpreter", "mode was not recorded on the source")
        for _ in range(18):
            frozen = step(session, pid)
            require(frozen["last_engine"] == 0, "native callback ran with interpreter forced")
        image.unlink()
        top = session.command(f"migration-frame {pid} 0")
        outer = session.command(f"migration-frame {pid} 1")
        require(top.get("ok") and outer.get("ok"), "nested source frames unavailable")
        require(top["pc"] == frozen["pc"] and top["sequence"] == frozen["steps"] and
                top["instance"] == outer["instance"] and top["image_bytes"] == len(disk),
                "source frame coordinates or instance identity changed")
        actual = bytearray()
        while len(actual) < len(disk):
            count = min(127, len(disk) - len(actual))
            reply = session.command(f"migration-code {pid} 0 {len(actual)} {count}")
            require(reply.get("ok") and reply["sequence"] == top["sequence"], "torn image capture")
            actual.extend(bytes.fromhex(reply["hex"]))
        require(actual == disk, "captured code differs from the original loaded bytes")
        require(not session.command(f"migration-code {pid} 0 {len(actual)} 1").get("ok"),
                "out-of-range code read accepted")
        stage(runtime, image.parent, bytes(actual), mode)
        require(retained(session, pid)["steps"] == top["sequence"], "receiver preparation advanced source")
        require(session.command(f"engine {pid} auto").get("ok"), "auto restoration refused")
        recovered = [step(session, pid) for _ in range(18)]
        require(all(row["engine"] == "auto" for row in recovered), "owner remained in interpreter-only mode")
        if mode == "--jit":
            require(any(row["last_engine"] == 1 for row in recovered), "JIT did not resume")
        session.command(f"terminate {pid}")
        out, err = process.communicate(timeout=10)
        require(not process.returncode, out + err)
    finally:
        session.close()
        if process.poll() is None:
            process.kill()
            process.wait()
    print(f"PASS {mode}: retained Dis boundary, exact code upload and receiver preparation without init")


def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    with TemporaryDirectory(prefix="disvm-migration-source-") as directory:
        work = Path(directory)
        image = work / "source.dis"
        example = root.parent / "examples/live-migration"
        (work / "owner").mkdir()
        (work / ".vfs").mkdir()
        compile_image(compiler, include, root, example / "stage.b", work / "stage.dis")
        compile_image(compiler, include, root, root.parent / "examples/remote-scalar/styx-owner.b",
                      work / "owner/owner.dis")
        for mode in ("--jit", "--no-jit"):
            compile_image(compiler, include, root, example / "source.b", image)
            verify(runtime, image, mode)


if __name__ == "__main__":
    main()
