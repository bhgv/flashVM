# Copyright (c) 2026 bhgv
# EN: Build a Limbo caller with binary-only interfaces and bind it locally and over Styx.
# RU: Собрать клиента Limbo по интерфейсам из образов и связать локально и через Styx.
import argparse
from contextlib import suppress
from pathlib import Path
import shutil
import socket
import struct
import subprocess
from tempfile import TemporaryDirectory
from threading import Thread
import zlib

from mixed_pair import compile_movie
from run import compile_image, exchange, listener_port, paired_exchange, stream_pair, verify_exchange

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
def native_exchange(args, mode, owner, client, expected, image="client.dis"):
    (owner / "done").unlink(missing_ok=True)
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
                                             "--at", "/peer", "--", "--native-spawn", mode, image],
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


# EN: Extract the exact raw metadata and verify the reference zlib stream consumed all input.
# RU: Извлечь точные метаданные и проверить полное потребление потока zlib.
def public_description(image):
    size, footer = struct.unpack(">I8s", image[-12:])
    if footer != b"DISMETA1":
        raise RuntimeError("missing compressed metadata footer")
    packed = image[-12 - size:-12]
    fields, declaration = struct.unpack(">II", packed[:8])
    stream = zlib.decompressobj()
    raw = stream.decompress(packed[8:]) + stream.flush()
    if (stream.unused_data or not stream.eof or fields + declaration != len(raw) or
            raw[fields:fields + 4] != b"DIM1" or size + 12 >= len(raw)):
        raise RuntimeError("invalid or uncompressed example metadata")
    return raw[fields:]


# EN: Save the native Dis owner's exact generation through the installed fetch tool.
# RU: Сохранить описание точного поколения Dis через штатную команду выгрузки.
def fetch_native(args, mode, owner, client, expected):
    (owner / "done").unlink()
    if args.tcp:
        with subprocess.Popen([args.fetch, "--listen", "127.0.0.1", "0", "--binary", "--live", "catalogue.dis"],
                              cwd=client, stdout=subprocess.PIPE, stderr=subprocess.PIPE) as reader:
            try:
                port = listener_port(reader.stderr, timeout=5)
                with subprocess.Popen([args.runtime, "--styx-mount-tcp", "127.0.0.1", port, "--at", "/peer",
                                       "--live-dis-load", "--", "--native-spawn", mode, "owner.dis"],
                                      cwd=owner, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True) as provider:
                    try:
                        data, errors = reader.communicate(timeout=10)
                        if reader.returncode or data != expected:
                            raise RuntimeError(errors.decode(errors="replace"))
                        (client / "native.module-info").write_bytes(data)
                        (owner / "done").write_bytes(b"1")
                        output, _ = provider.communicate(timeout=7)
                        if provider.returncode:
                            raise RuntimeError(output)
                    finally:
                        if provider.poll() is None:
                            provider.kill()
            finally:
                if reader.poll() is None:
                    reader.kill()
        return
    caller, server = stream_pair(args.tcp)
    with caller, server:
        with subprocess.Popen([args.runtime, "--styx-mount-fd", str(server.fileno()), "--at", "/peer",
                               "--live-dis-load", "--", "--native-spawn", mode, "owner.dis"],
                              cwd=owner, pass_fds=(server.fileno(),), stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True) as provider:
            server.close()
            try:
                result = subprocess.run([args.fetch, "--fd", str(caller.fileno()), "--reverse", "--binary",
                                         "--live", "catalogue.dis"], cwd=client,
                                        pass_fds=(caller.fileno(),), capture_output=True, timeout=10)
                if result.returncode or result.stdout != expected:
                    raise RuntimeError("native Styx metadata differs from the opened image: " +
                                       result.stderr.decode(errors="replace"))
                (client / "native.module-info").write_bytes(result.stdout)
                (owner / "done").write_bytes(b"1")
                output, _ = provider.communicate(timeout=7)
                if provider.returncode:
                    raise RuntimeError(output)
            finally:
                if provider.poll() is None:
                    provider.kill()


# EN: Mount a FlashVM provider over the normal paired protocol and save its description.
# RU: Смонтировать провайдер FlashVM по штатному протоколу и сохранить описание.
def fetch_flash(args, mode, source, owner, client, expected):
    shutil.copyfile(owner / "catalogue.dis", client / "catalogue.dis")
    shutil.copyfile(Path(__file__).with_name("named_movie_upload.b"), client / "named_movie_upload.b")
    shutil.copyfile(source / "flash-reader.b", client / "flash-reader.b")
    (client / "flash.module-info").touch()
    compile_image(args, client, client / "flash-reader.b", "reader.dis")
    compile_movie(args, client, source / "flash-publish.as", "flash-interface", (source / "flash-increment.as",))
    for target in ("reader.dis", "recompiled.dis"):
        paired_exchange(client,
                        lambda method: [args.player, *method, mode],
                        lambda method: [args.runtime, *method, "--at", "/peer", "--", "--native-spawn", mode, target],
                        "PASS FlashVM exported public interface and typed Dis load", tcp=args.tcp)
        (client / "catalogue.dis").unlink()
        if (client / "flash.module-info").read_bytes() != expected:
            raise RuntimeError("FlashVM changed the public description during publication")
        if target == "reader.dis":
            body = (client / "flash-reader.b").read_text(encoding="utf-8")
            (client / "recompiled.b").write_text(
                body.replace('include "catalogue.dis"', 'include "flash.module-info"'), encoding="utf-8")
            compile_image(args, client, client / "recompiled.b", "recompiled.dis")
            shutil.copyfile(owner / "catalogue.dis", client / "catalogue.dis")


# EN: Compile a separate client using only a copied description as its target interface.
# RU: Собрать отдельного клиента, располагающего только копией интерфейса цели.
def bind_saved(args, mode, owner, client, expected):
    body = (client / "client.b").read_text(encoding="utf-8")
    saved = client / "native.b"
    saved.write_text(body.replace('include "catalogue.dis"', 'include "native.module-info"'), encoding="utf-8")
    image = compile_image(args, client, saved, "native.dis")
    native_exchange(args, mode, owner, client, expected, image.name)


# EN: Build two separate source trees and verify both runtime bindings.
# RU: Собрать две отдельные директории и проверить оба связывания.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("source", "runtime", "limbo", "device", "fetch"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    for name in ("player", "as2", "fir", "fir-opt", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve())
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
        description = public_description(catalogue.read_bytes())
        fetch_native(args, mode, owner, client, description)
        bind_saved(args, mode, owner, client, expected)
        source_size, name_size = struct.unpack(">IH", description[4:10])
        declaration = description[10 + name_size:10 + name_size + source_size].decode("utf-8")
        exchange(client, lambda fd: [args.device, fd, catalogue],
                 lambda fd: [args.fetch, "--fd", fd, "--module", "mounted/catalogue.dis"],
                 declaration, tcp=args.tcp)
        if args.player:
            fetch_flash(args, mode, source, owner, client, description)


if __name__ == "__main__":
    main()
