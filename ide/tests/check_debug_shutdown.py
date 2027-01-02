# Copyright (c) 2026 bhgv
"""Quit the paired desktop during stalled Dis debug I/O. / Закрыть IDE при зависшем подключении."""

import argparse
import os
from pathlib import Path
import select
from shutil import copy2, copytree
import socket
import subprocess
from tempfile import TemporaryDirectory
import time

from check_paired_desktop import build_movie
from run import stream_pair


# EN: Delegate connected streams and deliberately leave the attach reply unreadable.
# RU: Выдать соединённые потоки и оставить ответ на подключение без данных.
def check(args, work, movie, mode):
    assets = work / "assets"
    assets.mkdir(parents=True)
    for module in args.assets.glob("*.dis"):
        copy2(module, assets / module.name)
    copytree(args.assets / "fonts", assets / "fonts")
    copy2(movie, assets / "desktop-view.swf")
    gui, dis = stream_pair(False)
    read_command, send_command = socket.socketpair()
    read_reply, send_reply = socket.socketpair()
    with gui, dis, read_command, send_command, read_reply, send_reply:
        provider = subprocess.Popen(
            [args.player, "--fd", str(gui.fileno()), mode, "--window"],
            cwd=work, pass_fds=(gui.fileno(),), stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        )
        gui.close()
        requester = subprocess.Popen(
            [args.disvm / "disvm", "--styx-mount-fd", str(dis.fileno()), "--at", "/rpc", "--assets", assets,
             "--fd", "8", str(send_command.fileno()), "--fd-wait", "9", str(read_reply.fileno()),
             "--", "--native-spawn", mode, args.assets / "desktop-paired.dis"],
            cwd=work, pass_fds=(dis.fileno(), send_command.fileno(), read_reply.fileno()),
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        )
        dis.close()
        send_command.close()
        read_reply.close()
        try:
            if not select.select([read_command], [], [], 10)[0] or read_command.recv(640) != b"hello 0\n":
                raise RuntimeError("The IDE did not open the delegated debugger streams")
            deadline = time.monotonic() + 5
            output = b""
            while b"DEBUG SHUTDOWN requested\n" not in output:
                remaining = deadline - time.monotonic()
                if remaining <= 0 or not select.select([provider.stdout], [], [], remaining)[0]:
                    raise RuntimeError("The desktop quit request was not sent")
                received = os.read(provider.stdout.fileno(), 4096)
                if not received:
                    raise RuntimeError(f"The player ended before the quit request: {output!r}")
                output += received
            began = time.monotonic()
            deadline = began + 1.2
            remote, _ = requester.communicate(timeout=deadline - time.monotonic())
            provider.communicate(timeout=max(0.01, deadline - time.monotonic()))
            if requester.returncode or provider.returncode or b"acknowledged shutdown" not in remote:
                raise RuntimeError(f"Unclean desktop shutdown: {remote!r}")
            print(f"PASS stalled debugger shutdown {mode} in {time.monotonic() - began:.3f}s", flush=True)
        finally:
            for process in (requester, provider):
                if process.poll() is None:
                    process.kill()
                    process.wait()


# EN: Build the stock desktop plus its quit observer and check both engines.
# RU: Собрать штатную IDE с наблюдателем выхода и проверить оба движка.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl", "assets"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    os.environ.setdefault("SDL_VIDEODRIVER", "dummy")
    os.environ.setdefault("SDL_AUDIODRIVER", "dummy")
    with TemporaryDirectory(prefix="paired-debug-shutdown-") as directory:
        root = Path(directory)
        observer = Path(__file__).with_name("paired-debug-shutdown.as")
        movie = build_movie(root / "desktop-view.swf", args.as2, args.fir, args.swl, (observer,), fps=1)
        for mode in ("--no-jit", "--jit"):
            check(args, root / mode[2:], movie, mode)


if __name__ == "__main__":
    main()
