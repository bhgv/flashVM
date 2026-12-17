#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify SharedObject traffic on the same TCP connection as NetConnection.call."""
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import zlib

from rtmp_sessions import Peer, amf_number, amf_string, send


def name(value):
    """RTMP counted UTF-8 field, without an AMF type byte."""
    value = value.encode("ascii")
    return struct.pack(">H", len(value)) + value


def event(kind, value=b""):
    """Build one counted event independently of the VM's codec."""
    return struct.pack(">BI", kind, len(value)) + value


def packet(version, data):
    """Build a message for the persistent test subscription."""
    return name("fixture") + struct.pack(">III", version, 2, 0) + data


def expect(peer, version, data):
    """Check all bytes of an application-level SharedObject message."""
    kind, stream, body = peer.packet()
    while kind <= 6:
        kind, stream, body = peer.packet()
    if (kind, stream, body) != (19, 0, packet(version, data)):
        raise AssertionError(("unexpected SharedObject packet", kind, stream, body, packet(version, data)))


def exchange(peer):
    """Exercise one complete subscription, AMF0/AMF3 callbacks and release."""
    peer.handshake()
    txn, args = peer.command("connect")
    if txn != 1 or name("app") + amf_string("live") not in args:
        raise AssertionError(("unexpected application", txn, args))
    send(peer.sock, 20, amf_string("_result") + amf_number(txn) + b"\x05\x03" +
         name("code") + amf_string("NetConnection.Connect.Success") + b"\0\0\x09")
    expect(peer, 0, event(1))
    send(peer.sock, 19, packet(1, event(11) + event(4, name("decoy") + b"\x05") + b"\x04\0\0\0\x01"))
    send(peer.sock, 19, packet(1, event(11) + event(8) + event(4, name("remote") + amf_number(7))))
    expect(peer, 1, event(3, name("local") + amf_number(9)))
    expect(peer, 1, event(6, amf_string("ready") + b"\x11\x06\x05ok"))
    send(peer.sock, 19, packet(2, event(5, name("local"))))
    expect(peer, 2, event(3, name("timed") + b"\x11\x04\x04"))
    send(peer.sock, 16, b"\0" + packet(3, event(6, amf_string("finish") + b"\x11\x06\x09done")))
    expect(peer, 3, event(2))
    txn, args = peer.command("afterShared")
    if txn != 0 or args != b"\x05" + amf_number(9):
        raise AssertionError(("unexpected call after Release", txn, args))


def movie(path, endpoint):
    """Replace the counted fixture URL without changing the SWF's lengths."""
    raw = path.read_bytes()
    source = b"rtmp://127.0.0.1:19350/live"
    compressed = raw.startswith(b"CWS")
    body = zlib.decompress(raw[8:]) if compressed else raw[8:]
    if len(endpoint) != len(source) or body.count(source) != 1:
        raise AssertionError("incorrect fixture endpoint")
    body = body.replace(source, endpoint)
    return raw[:8] + (zlib.compress(body) if compressed else body)


def main():
    """Run the source-built SWF and an independent application peer."""
    player, mode, fixture = sys.argv[1:]
    features = subprocess.check_output([player, "--version"])
    if b"rtmp_sessions=yes" not in features or (mode == "--jit" and b"jit_backend=available" not in features):
        return 77
    with socket.socket() as listener, tempfile.TemporaryDirectory() as output:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(8)
        endpoint = "rtmp://127.0.0.1:{}/live".format(listener.getsockname()[1])
        failures = []

        def serve():
            """Capture errors from the socket thread for CTest."""
            try:
                accepted, _ = listener.accept()
                with accepted:
                    accepted.settimeout(6)
                    exchange(Peer(accepted))
            except Exception as error:
                failures.append(error)

        swf = Path(output) / "remote-shared.swf"
        swf.write_bytes(movie(Path(fixture), endpoint.encode("ascii")))
        worker = threading.Thread(target=serve, daemon=True)
        worker.start()
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   ALL_PROXY="http://127.0.0.1:1", NO_PROXY="")
        command = [player, mode, "--async-loads", "--rtmp-sessions", "--mute", "--fps", "100", "--frames", "240",
                   "--rtmp-endpoint", endpoint, str(swf)]
        result = subprocess.run(command, env=env, capture_output=True, timeout=12)
        worker.join(timeout=8)
        if result.returncode or worker.is_alive() or failures:
            raise AssertionError((result.stdout.decode(errors="replace"), result.stderr.decode(errors="replace"), failures))
    print("PASS remote SharedObject Use, atomic sync, AMF0/AVMPlus, automatic change, Release and connection reuse")
    return 0


if __name__ == "__main__":
    sys.exit(main())
