# Copyright (c) 2026 bhgv
# EN: Build a Limbo caller with binary-only interfaces and bind it locally and over Styx.
# RU: Собрать клиента Limbo по интерфейсам из образов и связать локально и через Styx.
import argparse
from contextlib import suppress
from pathlib import Path
import shutil
import socket
import subprocess
from tempfile import TemporaryDirectory
from threading import Thread

from run import compile_image, exchange, stream_pair, verify_exchange

MUX_HEADER = 12  # P9MX v1 header including its little-endian payload length.
MUX_PAYLOAD = 1024  # Maximum payload of one frame in the selected profile.


# EN: Swap the lanes of two mounted Dis VMs without interpreting their 9P messages.
# RU: Поменять потоки двух DisVM, не разбирая сообщения 9P.
def relay(source, target):
    try:
        with source.makefile("rb") as stream:
            while frame := stream.read(MUX_HEADER):
                if len(frame) != MUX_HEADER or frame[:5] != b"P9MX\x01" or frame[6] > 1:
                    raise ValueError("invalid P9MX header")
                size = int.from_bytes(frame[8:], "little")
                if size > MUX_PAYLOAD:
                    raise ValueError("invalid P9MX frame size")
                payload = stream.read(size)
                if len(payload) != size:
                    break
                target.sendall(frame[:6] + bytes([1 - frame[6]]) + frame[7:] + payload)
    except (BrokenPipeError, ConnectionResetError):
        pass
    finally:
        with suppress(OSError):
            target.shutdown(socket.SHUT_WR)


# EN: Exercise the native live service using the same Limbo client and loader.
# RU: Проверить нативную живую службу тем же клиентом и загрузчиком Limbo.
def native_exchange(args, mode, owner, client, expected):
    owner_end, provider = stream_pair(args.tcp)
    client_end, caller = stream_pair(args.tcp)
    with owner_end, provider, client_end, caller:
        workers = [Thread(target=relay, args=ends) for ends in ((provider, caller), (caller, provider))]
        for worker in workers:
            worker.start()
        try:
            with subprocess.Popen([args.runtime, "--styx-mount-fd", str(owner_end.fileno()), "--at", "/peer",
                                   "--live-dis-load", "--", "--native-spawn", mode, "owner.dis"],
                                  cwd=owner, pass_fds=(owner_end.fileno(),), stdout=subprocess.PIPE,
                                  stderr=subprocess.STDOUT, text=True) as process:
                owner_end.close()
                try:
                    result = subprocess.run([args.runtime, "--styx-mount-fd", str(client_end.fileno()),
                                             "--at", "/peer", "--", "--native-spawn", mode, "client.dis"],
                                            cwd=client, pass_fds=(client_end.fileno(),), stdout=subprocess.PIPE,
                                            stderr=subprocess.STDOUT, text=True, timeout=10)
                    client_end.close()
                    (owner / "done").write_bytes(b"1")
                    verify_exchange(process, result, expected, ())
                finally:
                    if process.poll() is None:
                        process.kill()
        finally:
            for endpoint in (provider, caller):
                with suppress(OSError):
                    endpoint.shutdown(socket.SHUT_RDWR)
            for worker in workers:
                worker.join()


# EN: Build two separate source trees and verify both runtime bindings.
# RU: Собрать две отдельные директории и проверить оба связывания.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "runtime", "limbo", "device"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    parser.add_argument("--jit", action="store_true")
    parser.add_argument("--tcp", action="store_true")
    args = parser.parse_args()
    source = Path(__file__).resolve().parents[2] / "examples/disvm/embedded-interface"
    mode = "--jit" if args.jit else "--no-jit"
    expected = "PASS embedded declaration and typed Dis load"
    with TemporaryDirectory(prefix="styx-embedded-interface-") as temporary:
        root = Path(temporary)
        owner = root / "owner"
        client = root / "client"
        owner.mkdir()
        client.mkdir()
        for name in ("catalogue.m", "catalogue.b"):
            shutil.copyfile(source / name, owner / name)
        catalogue = compile_image(args, owner, owner / "catalogue.b", "catalogue.dis")
        compile_image(args, owner, source / "owner.b", "owner.dis")
        (owner / "catalogue.m").unlink()
        shutil.copyfile(catalogue, client / "catalogue.dis")
        compile_image(args, client, args.source / "limbo/styxmodule.b", "styxmodule.dis")
        shutil.copyfile(source / "client.b", client / "client.b")
        compile_image(args, client, client / "client.b", "client.dis")

        # The client directory has only compiled public declarations.
        # В каталоге клиента только скомпилированные открытые декларации.
        completed = subprocess.run([args.runtime, "--native-spawn", mode, "client.dis"], cwd=client,
                                   capture_output=True, text=True, timeout=10, check=True)
        if expected not in completed.stdout:
            raise RuntimeError(completed.stdout + completed.stderr)
        print(completed.stdout, end="")

        # For the mounted test remove the local target image too.
        # Для проверки через Styx убираем также локальный образ цели.
        (client / "catalogue.dis").unlink()
        exchange(client, lambda fd: [args.device, fd, catalogue],
                 lambda fd: [args.runtime, "--styx-mount-fd", fd, "--at", "/peer", "--",
                             "--native-spawn", mode, "client.dis"],
                 expected, tcp=args.tcp)
        native_exchange(args, mode, owner, client, expected)


if __name__ == "__main__":
    main()
