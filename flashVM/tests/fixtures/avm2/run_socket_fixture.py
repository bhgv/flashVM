#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile a Player 9 Socket test for an ephemeral loopback port.
Собрать проверку Socket Player 9 для временного локального порта.
"""
import argparse
import os
from pathlib import Path
import socket
import subprocess
import tempfile


def compile_movie(work, port, sdk, playerglobal):
    """Build the fixture against Player 9 with the selected port.
    Собрать проверку с выбранным портом и каталогом Player 9.
    """
    fixtures = Path(__file__).resolve().parent
    config = work / "flex.xml"
    config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n')
    movie = work / "Socket.swf"
    env = dict(os.environ, FLEX_HOME=str(sdk))
    subprocess.run(
        [
            sdk / "bin/mxmlc",
            "-load-config=" + str(config),
            "-compiler.external-library-path=" + str(playerglobal),
            "-compiler.source-path=" + str(fixtures),
            f"-define=CONFIG::socketPort,{port}",
            "-compiler.compress=false",
            "-compiler.omit-trace-statements=false",
            "-static-link-runtime-shared-libraries=true",
            "-compiler.debug=false",
            "-target-player=9.0.0",
            "-swf-version=9",
            "-output=" + str(movie),
            fixtures / "demo/Player9SocketMovie.as",
        ],
        env=env,
        check=True,
        timeout=30,
    )
    return movie


def exchange(peer):
    """Read the complete request with an embedded NUL, then reply and close.
    Прочитать запрос со встроенным NUL, затем ответить и закрыть соединение.
    """
    with peer:
        peer.settimeout(3)
        request = b""
        while len(request) < 5:
            chunk = peer.recv(5 - len(request))
            if not chunk:
                break
            request += chunk
        if request != b"4\x12\x00\xdf\xff":
            raise ValueError(f"Unexpected Socket request {request!r}")
        peer.sendall(b"xV")
        peer.sendall(b"\xc4\xe0")
        peer.shutdown(socket.SHUT_WR)


def run(runner, sdk, playerglobal, sessions):
    """Serve the accepted attempts and propagate the VM runner's status.
    Обслужить разрешённые подключения и передать статус проверки VM.
    """
    with socket.socket() as listener, tempfile.TemporaryDirectory() as work:
        listener.bind(("127.0.0.1", 0))
        listener.listen(sessions)
        listener.settimeout(0.1)
        port = listener.getsockname()[1]
        movie = compile_movie(Path(work), port, sdk, playerglobal)
        with subprocess.Popen([*runner, str(movie), str(port)]) as process:
            try:
                for _ in range(sessions):
                    for _ in range(50):
                        try:
                            peer, _ = listener.accept()
                        except TimeoutError:
                            if process.poll() is not None:
                                raise RuntimeError(f"VM stopped with exit code {process.returncode}")
                        else:
                            exchange(peer)
                            break
                    else:
                        raise TimeoutError("VM did not connect")
                if process.wait(timeout=10) != 0:
                    raise RuntimeError(f"VM returned {process.returncode}")
            finally:
                if process.poll() is None:
                    process.terminate()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sdk", type=Path, required=True)
    parser.add_argument("--playerglobal", type=Path, required=True)
    parser.add_argument("--sessions", type=int, default=2)
    parser.add_argument("runner", nargs="+")
    args = parser.parse_args()
    run(args.runner, args.sdk.resolve(), args.playerglobal.resolve(), args.sessions)
