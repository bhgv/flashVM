# Copyright (c) 2026 bhgv
# EN: Move a Dis job over an independent Styx stream while retaining its real FlashVM VFS grant.
# RU: Перенести задание Dis по отдельному Styx-потоку, удержав выдачу VFS реального FlashVM.
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

from debugger.client import PipeDebugger
from test_migration_resources import carriers
from test_migration_resume import marker
from test_migration_waits import move
from test_owner_location import compile_image
from test_retained_debug import require

EXPECTED = b"same player after transfer\n"  # Written by the restored job after it reopens the original grant.


# EN: Run a FlashVM player plus two DisVMs and check the receiver's exact result.
# RU: Запустить плеер FlashVM и две DisVM, затем проверить точный результат на получателе.
def verify(runtime, player, source_dir, receiver_dir, mode):
    primary, presentation = carriers()
    transfer, destination = carriers()
    result = receiver_dir / "provider-result.txt"
    result.write_bytes(b"")
    source = None
    processes = []
    with primary, presentation, transfer, destination:
        try:
            processes.append(subprocess.Popen(
                [player, "--fd", str(presentation.fileno()), mode], cwd=source_dir,
                pass_fds=(presentation.fileno(),), stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True,
            ))
            presentation.close()
            processes.append(subprocess.Popen(
                [runtime, "--styx-serve-fd", str(destination.fileno()), "--persistent", "--receive-for-transfer",
                 "moved.dis", "--", "--native-spawn", mode, "owner.dis"], cwd=receiver_dir,
                pass_fds=(destination.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True,
            ))
            destination.close()
            source = PipeDebugger(
                runtime, ["--native-spawn", "--migration-source", mode, "playerlink.dis"],
                launcher=("--styx-mount-fd", str(primary.fileno()), "--at", "/rpc", "--library-bidir-fd",
                          str(transfer.fileno()), "--library-at", "/transfer", "--migration-at", "/transfer", "--"),
                cwd=source_dir, pass_fds=(primary.fileno(), transfer.fileno()), stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT, text=True,
            )
            processes.append(source.process)
            primary.close()
            transfer.close()
            marker(source.process, "mounted primary player ready")
            move(source, source.command("list 0")["pid"], name="moved.dis")
            for process in reversed(processes):
                output, _ = process.communicate(timeout=10)
                require(not process.returncode, output)
            require(result.read_bytes() == EXPECTED, "receiver did not reopen the original FlashVM grant")
        except (RuntimeError, subprocess.TimeoutExpired) as problem:
            for process in processes:
                if process.poll() is None:
                    process.kill()
            outputs = [process.communicate(timeout=5)[0] for process in processes]
            raise RuntimeError(f"{mode}: {problem}\n" + "\n".join(outputs)) from problem
        finally:
            if source:
                source.close()
            for process in processes:
                if process.poll() is None:
                    process.kill()
                    process.wait()


# EN: Ensure a read-only dependency cannot be selected as the migration transport.
# RU: Убедиться, что односторонний маунт нельзя выбрать транспортом переноса.
def verify_refusal(runtime):
    result = subprocess.run(
        [runtime, "--styx-mount-fd", "3", "--library-fd", "4", "--library-at", "/transfer",
         "--migration-at", "/transfer", "--", "missing.dis"], capture_output=True, text=True, timeout=5,
    )
    require(result.returncode == 2 and "--migration-at requires a distinct" in result.stderr, result.stderr)


# EN: Compile the fixtures locally and run the paired path in both execution modes.
# RU: Собрать образы программ и проверить парный перенос в обоих режимах исполнения.
def main():
    runtime, player, compiler, include = (Path(value).resolve() for value in sys.argv[1:5])
    root = Path(__file__).resolve().parent
    verify_refusal(runtime)
    with TemporaryDirectory(prefix="disvm-migration-transport-") as temporary:
        source = Path(temporary) / "source"
        receiver = Path(temporary) / "receiver"
        source.mkdir()
        receiver.mkdir()
        example = root.parent / "examples/live-migration/playerlink.b"
        compile_image(compiler, include, root, example, source / "playerlink.dis")
        owner = root.parent / "examples/remote-scalar/styx-owner.b"
        compile_image(compiler, include, root, owner, receiver / "owner.dis")
        (receiver / "proceed").touch()
        for mode in ("--jit", "--no-jit"):
            verify(runtime, player, source, receiver, mode)
            print(f"PASS {mode}: independent migration carrier and original FlashVM VFS grant")


if __name__ == "__main__":
    main()
