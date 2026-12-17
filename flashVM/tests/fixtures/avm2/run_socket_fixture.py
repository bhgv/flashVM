#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Compile a Player 9 Socket test for an ephemeral loopback port.
Собрать проверку Socket Player 9 для временного локального порта.
"""
import argparse
import os
from pathlib import Path
import socket
import struct
import subprocess
import tempfile


def compile_movie(work, port, mxmlc, playerglobal, optimized, xml):
    """Build the fixture against Player 9 with the selected port.
    Собрать проверку с выбранным портом и каталогом Player 9.
    """
    fixtures = Path(__file__).resolve().parent
    config = work / "flex.xml"
    config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n')
    movie = work / "Socket.swf"
    env = dict(os.environ, FLEX_HOME=str(mxmlc.parent.parent))
    subprocess.run(
        [
            mxmlc,
            "-load-config=" + str(config),
            "-compiler.external-library-path=" + str(playerglobal),
            "-compiler.source-path=" + str(fixtures),
            f"-define=CONFIG::socketPort,{port}",
            f"-compiler.optimize={optimized}",
            "-compiler.compress=false",
            "-compiler.omit-trace-statements=false",
            "-static-link-runtime-shared-libraries=true",
            "-compiler.debug=false",
            "-target-player=9.0.0",
            "-swf-version=9",
            "-output=" + str(movie),
            fixtures / ("demo/Player9XMLSocketMovie.as" if xml else "demo/Player9SocketMovie.as"),
        ],
        env=env,
        check=True,
        timeout=30,
    )
    return movie


REQUEST = (struct.pack("<BbhiIfdH", 1, -7, 0x1234, -7654321, 0xFEDCBA98, 1.5, -9.25, 2)
           + b"HiN\x00\xdf\xffXY\x04\x25\x01\x01")  # Socket output with AMF3 int 37 and AMF0 true.
REPLY = (struct.pack("<BbBhHiIfdH", 0, -17, 254, -301, 0x5923, -123456, 0xF0123456, -1.25, 0.125, 2)
         + b"OKA\x00\xc4\xe0\xa0\x00\xb1\x04\x4f\x00" + struct.pack(">d", 9.5))  # Peer data, fixed-order AMF0.


def expect(peer, expected):
    """Read exactly the expected bytes from peer or report the mismatch.
    Прочитать ожидаемые байты из peer либо сообщить о несовпадении.
    """
    received = bytearray()
    while len(received) < len(expected):
        chunk = peer.recv(len(expected) - len(received))
        if not chunk:
            break
        received.extend(chunk)
    if received != expected:
        raise ValueError(f"Expected Socket request {expected!r}, received {bytes(received)!r}")


def exchange(peer, remote_close):
    """Wait for the guest to observe the partial packet before completing the response.
    Дождаться проверки неполного пакета в госте и отправить остаток ответа.
    """
    with peer:
        peer.settimeout(3)
        expect(peer, REQUEST)
        peer.sendall(REPLY[:1])
        expect(peer, b"p")
        peer.sendall(REPLY[1:])
        if remote_close:
            expect(peer, b"q")
            peer.shutdown(socket.SHUT_WR)
        elif peer.recv(1):
            raise ValueError("Socket wrote unexpected data while closing locally")


def exchange_xml(peer, remote_close):
    """Check zero terminators and reply in split and coalesced writes.
    Сверить нулевые разделители и ответить раздельными и объединёнными записями.
    """
    with peer:
        peer.settimeout(3)
        expect(peer, "<data>é</data>".encode() + b"\0")
        peer.sendall(b"fi")
        peer.sendall(b"rst\0second\0")
        if remote_close:
            expect(peer, b"done\0")
            peer.shutdown(socket.SHUT_WR)
        elif peer.recv(1):
            raise ValueError("XMLSocket wrote unexpected data while closing locally")


def run(runner, mxmlc, playerglobal, optimized, sessions, xml):
    """Serve the accepted attempts and propagate the VM runner's status.
    Обслужить разрешённые подключения и передать статус проверки VM.
    """
    if sessions is None:
        sessions = int(subprocess.check_output([*runner, "--modes"], text=True, timeout=5))
    with socket.socket() as listener, tempfile.TemporaryDirectory() as work:
        listener.bind(("127.0.0.1", 0))
        listener.listen(sessions)
        listener.settimeout(0.1)
        port = listener.getsockname()[1]
        movie = compile_movie(Path(work), port, mxmlc, playerglobal, optimized, xml)
        mode = ["--xml"] if xml else []
        with subprocess.Popen([*runner, str(movie), str(port), *mode]) as process:
            try:
                for connection in range(sessions * 2):
                    for _ in range(50):
                        try:
                            peer, _ = listener.accept()
                        except TimeoutError:
                            if process.poll() is not None:
                                raise RuntimeError(f"VM stopped with exit code {process.returncode}")
                        else:
                            check = exchange_xml if xml else exchange
                            check(peer, remote_close=connection % 2 == 1)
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
    compiler = parser.add_mutually_exclusive_group(required=True)
    compiler.add_argument("--sdk", type=Path)
    compiler.add_argument("--mxmlc", type=Path)
    parser.add_argument("--playerglobal", type=Path, required=True)
    parser.add_argument("--optimized", choices=("false", "true"), default="true")
    parser.add_argument("--sessions", type=int, choices=(1, 2))
    parser.add_argument("--xml", action="store_true")
    parser.add_argument("runner", nargs="+")
    args = parser.parse_args()
    mxmlc = args.mxmlc or args.sdk / "bin/mxmlc"
    run(args.runner, mxmlc.resolve(), args.playerglobal.resolve(), args.optimized, args.sessions, args.xml)
