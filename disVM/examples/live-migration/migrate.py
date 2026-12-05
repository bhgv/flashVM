# Copyright (c) 2026 bhgv
# EN: Move one already-running Dis resident through the private debugger and Styx.
# RU: Перенести работающего резидента Dis через приватный отладчик и Styx.
import argparse
import json
import os
from pathlib import Path
import select
import socket
import struct
import subprocess
import sys
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "runtime"))
from debugger.client import SocketDebugger


# EN: Open a pidfd for the exact Linux debug server and verify its session on that connection.
# RU: Открыть pidfd конкретного сервера отладки и проверить его сессию на том же соединении.
def source_pidfd(debugger):
    with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as peer:
        peer.settimeout(5)
        peer.connect(debugger.path)
        size = struct.calcsize("3i")
        pid, _, _ = struct.unpack("3i", peer.getsockopt(socket.SOL_SOCKET, socket.SO_PEERCRED, size))
        handle = os.pidfd_open(pid)
        try:
            peer.sendall(b"hello 0\n")
            with peer.makefile("rb") as response:
                if json.loads(response.readline(4096)).get("session") != debugger.session:
                    raise RuntimeError("source debugger session changed")
            return handle
        except BaseException:
            os.close(handle)
            raise


# EN: Require acknowledgement from the pinned debugger session.
# RU: Требовать подтверждение от закреплённой сессии отладки.
def acknowledged(debugger, command):
    response = debugger.command(command, timeout=30)
    if not response.get("ok"):
        raise RuntimeError(f"{command}: {response}")
    return response


# EN: Wait for an acknowledged interpreter boundary without advancing unrelated processes.
# RU: Дождаться подтверждённой границы интерпретатора без движения других процессов.
def retained(debugger, pid):
    deadline = time.monotonic() + 10
    while time.monotonic() < deadline:
        status = acknowledged(debugger, f"status {pid}")
        if status["state"] == "paused" and status["retained"]:
            return status
        if status["state"] == "faulted" or status["fault_stop_refused"]:
            break
        time.sleep(0.005)
    raise RuntimeError("source did not reach a retained instruction boundary")


# EN: Stream one frozen sequence into the RAM file consumed by the ordinary Styx uploader.
# RU: Передать один замороженный снимок в RAM-файл обычного загрузчика Styx.
def save_snapshot(debugger, pid, snapshot):
    acknowledged(debugger, f"pause {pid}")
    retained(debugger, pid)
    acknowledged(debugger, f"engine {pid} interpreter")
    for _ in range(32):
        header = debugger.command(f"migration-state {pid}", timeout=30)
        if header.get("ok"):
            break
        if header.get("error") != "source needs a complete local Dis stack":
            raise RuntimeError(f"source snapshot refused: {header}")
        acknowledged(debugger, f"step {pid}")
        retained(debugger, pid)
    if not header.get("ok"):
        raise RuntimeError(f"source did not reach a transferable stack: {header}")
    for offset in range(0, header["bytes"], 1024):
        count = min(1024, header["bytes"] - offset)
        part = acknowledged(debugger, f"migration-state {pid} {offset} {count}")
        chunk = bytes.fromhex(part["hex"])
        if part["sequence"] != header["sequence"] or len(chunk) != count:
            raise RuntimeError("source sequence changed while reading the snapshot")
        snapshot.write(chunk)
    snapshot.flush()
    return header["sequence"]


# EN: Wait for the upload client and its initial status without reading an endless guest stream.
# RU: Дождаться загрузчика и его начального статуса с ограничением времени.
def wait_prepared(client, timeout):
    if not select.select([client.stdout], [], [], timeout)[0]:
        raise TimeoutError("receiver preparation timed out")
    reply = client.stdout.readline().strip()
    if reply != "transfer receiver prepared":
        raise RuntimeError("receiver did not prepare: " + reply)


# EN: Fence the source before opening the commit gate in the same delegated Styx session.
# RU: Завершить источник до открытия шлюза commit в той же выданной сессии Styx.
def migrate(options):
    debugger = SocketDebugger(options.debug)
    source = source_pidfd(debugger)
    try:
        with os.fdopen(os.memfd_create("disvm-continuation"), "wb") as snapshot:
            sequence = save_snapshot(debugger, options.pid, snapshot)
            command = [options.disvm, "--styx-mount-fd", str(options.carrier), "--upload",
                       f"/proc/self/fd/{snapshot.fileno()}", "continuation.dis", "--",
                       "--native-spawn", options.activate]
            with subprocess.Popen(command, pass_fds=(options.carrier, snapshot.fileno()),
                                  stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True) as client:
                try:
                    wait_prepared(client, options.timeout)
                    if retained(debugger, options.pid)["steps"] != sequence:
                        raise RuntimeError("source advanced after the snapshot")
                    acknowledged(debugger, f"migration-retire {options.pid} {sequence}")
                    if not select.select([source], [], [], options.timeout)[0]:
                        raise TimeoutError("source retirement could not be confirmed")
                    output, _ = client.communicate("c", timeout=options.timeout)
                    if client.returncode:
                        raise RuntimeError("commit outcome requires receiver inspection: " + output.strip())
                    print(output, end="")
                finally:
                    if client.poll() is None:
                        client.kill()
    finally:
        os.close(source)


# EN: Parse only the already-delegated connection and existing debugger identity.
# RU: Принять уже выданное соединение и идентичность открытого отладчика.
def main():
    parser = argparse.ArgumentParser(description="Transfer one retained DisVM continuation over Styx")
    parser.add_argument("--debug", required=True, help="private source debugger socket")
    parser.add_argument("--pid", required=True, type=int, help="Dis PID reported by 'list 0'")
    parser.add_argument("--carrier", required=True, type=int, help="connected Styx file descriptor")
    parser.add_argument("--disvm", default="disvm")
    parser.add_argument("--activate", default="activate.dis")
    parser.add_argument("--timeout", type=float, default=120)
    options = parser.parse_args()
    try:
        migrate(options)
    except (RuntimeError, ValueError, OSError, subprocess.SubprocessError) as error:
        parser.exit(1, str(error) + "\n")


if __name__ == "__main__":
    main()
