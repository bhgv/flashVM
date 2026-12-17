#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Verify that two normal AVM1 plays use the same local RTMP application socket."""
import os
from pathlib import Path
import socket
import struct
import subprocess
import sys
import tempfile
import threading

from async_loading import equal, get, when
from child_loading import method_call, push, require
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from progressive_flv import picture
from rtmp_loopback import require_flag
from smoke import rect, tag

CHUNK = 128


def take(sock, size):
    """Read exactly one counted wire field from the fixture's accepted socket."""
    data = b""
    while len(data) < size:
        part = sock.recv(size - len(data))
        if not part:
            raise EOFError("RTMP client closed during a counted message")
        data += part
    return data


def amf_string(text):
    """Encode the AMF0 String used by connect, play and status objects."""
    data = text.encode("ascii")
    return b"\x02" + struct.pack(">H", len(data)) + data


def amf_number(value):
    """Encode a numbered RTMP command transaction."""
    return b"\0" + struct.pack(">d", value)


def send(sock, kind, payload, stream=0, stamp=0):
    """Write a full RTMP header and the basic continuation header for each chunk."""
    channel = 2 if kind == 4 else 3 if stream == 0 else 5
    header = (bytes([channel]) + stamp.to_bytes(3, "big") + len(payload).to_bytes(3, "big") +
              bytes([kind]) + stream.to_bytes(4, "little"))
    chunks = [payload[i:i + CHUNK] for i in range(0, len(payload), CHUNK)]
    sock.sendall(header + bytes([0xc0 | channel]).join(chunks))


class Peer:
    """Receive client commands and validate transactions across one connection."""

    def __init__(self, sock):
        self.sock = sock
        self.channels = {}

    def handshake(self):
        """Perform the plain RTMP handshake with a deterministic server clock."""
        client = take(self.sock, 1537)
        if client[0] != 3:
            raise AssertionError("wrong RTMP handshake version")
        self.sock.sendall(b"\x03" + b"\0" * 1536 + client[1:])
        take(self.sock, 1536)

    def packet(self):
        """Reassemble ordered control or command messages on bounded test channels."""
        while True:
            basic = take(self.sock, 1)[0]
            fmt, channel = basic >> 6, basic & 63
            if channel < 2:
                raise AssertionError(("unexpected test chunk channel", channel))
            if fmt == 0:
                header = take(self.sock, 11)
                length, kind = int.from_bytes(header[3:6], "big"), header[6]
                stream = int.from_bytes(header[7:11], "little")
                stamp, delta = int.from_bytes(header[:3], "big"), 0
                body = b""
            else:
                length, kind, stream, stamp, delta, body = self.channels.get(channel, (0, 0, 0, 0, 0, b""))
                if fmt == 1:
                    header = take(self.sock, 7)
                    length, kind = int.from_bytes(header[3:6], "big"), header[6]
                    delta = int.from_bytes(header[:3], "big")
                    stamp += delta
                elif fmt == 2:
                    delta = int.from_bytes(take(self.sock, 3), "big")
                    stamp += delta
                elif not body:
                    stamp += delta
            body += take(self.sock, min(CHUNK, length - len(body)))
            if len(body) == length:
                self.channels[channel] = (length, kind, stream, stamp, delta, b"")
                self.timestamp = stamp
                return kind, stream, body
            self.channels[channel] = (length, kind, stream, stamp, delta, body)

    def command(self, name, stream=0):
        """Require one command and return its transaction number and arguments."""
        while True:
            kind, actual_stream, body = self.packet()
            if kind == 20:
                prefix = amf_string(name)
                if actual_stream != stream or not body.startswith(prefix + b"\0"):
                    raise AssertionError((name, actual_stream, body[:100]))
                at = len(prefix) + 1
                return struct.unpack(">d", body[at:at + 8])[0], body[at + 8:]

    def play(self, stream, name, aggregate=False, start=-2):
        """Create, present and exhaust one media stream without closing the socket."""
        txn, args = self.command("createStream")
        if txn <= 1 or args != b"\x05":
            raise AssertionError((txn, args))
        send(self.sock, 20, amf_string("_result") + amf_number(txn) + b"\x05" + amf_number(stream))
        txn, args = self.command("play", stream)
        if txn != 0 or args != b"\x05" + amf_string(name) + amf_number(start):
            raise AssertionError(("unexpected play arguments", txn, args))
        send(self.sock, 4, struct.pack(">HI", 0, stream))
        red, green = picture(b"\0\0\xff", 10), picture(b"\0\xff\0", 50)
        if aggregate:
            send(self.sock, 22, red + green, stream, 100)
        else:
            send(self.sock, 9, red[11:-4], stream, 100)
            send(self.sock, 9, green[11:-4], stream, 140)
        send(self.sock, 4, struct.pack(">HI", 1, stream))
        txn, args = self.command("deleteStream")
        if txn != 0 or args != b"\x05" + amf_number(stream):
            raise AssertionError(("unexpected deleteStream arguments", txn, args))


def movie(address, allowed=True):
    """Check that application success precedes media and survives two Play.Stop events."""
    header = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3)
    attributes = tag(69, b"\x01\0\0\0")
    video = tag(60, struct.pack("<HHHHBB", 1, 0, 7, 9, 0, 0))
    placement = tag(26, b"\x22" + struct.pack("<HH", 1, 1) + b"display\0")
    setup = make("_root.connection", "NetConnection")
    setup += store("_root.closed", push(0)) + store("_root.opened", push(0)) + store("_root.done", push(0))
    setup += store("_root.stream", get("_root.connection") + push(1, "NetStream") + b"\x40")
    setup += invoke("_root.display", "attachVideo", get("_root.stream")) + b"\x17"
    code = get("info") + push("code") + b"\x4e"
    connection_events = store("_root.connectionCode", code)
    success = require("_root.opened", 0) + require_flag("_root.connection.isConnected", 1)
    success += store("_root.opened", push(1)) + method_call("_root.stream", "play", "first")
    connection_events += when(equal("_root.connectionCode", "NetConnection.Connect.Success"), success)
    close = require_flag("_root.connection.isConnected", 0) + store("_root.closed", push(1))
    connection_events += when(equal("_root.connectionCode", "NetConnection.Connect.Closed"), close)
    setup += handler("_root.connection", "onStatus", ("info",), connection_events)
    stream_events = store("_root.streamCode", code)
    stopped = require_flag("_root.connection.isConnected", 1) + require("_root.display.width", 1)
    stopped += store("_root.done", get("_root.done") + push(1) + b"\x47")
    stopped += when(equal("_root.done", 1), method_call("_root.stream", "play", "second", -1))
    stopped += when(equal("_root.done", 2), method_call("_root.stream", "close") +
                    require_flag("_root.connection.isConnected", 1) + method_call("_root.connection", "close"))
    stream_events += when(equal("_root.streamCode", "NetStream.Play.Stop"), stopped)
    setup += handler("_root.stream", "onStatus", ("info",), stream_events)
    setup += store("_root.accepted", invoke("_root.connection", "connect", push(address)))
    setup += require_flag("_root.accepted", int(allowed)) + require_flag("_root.connection.isConnected", 0)
    setup += store("_root.frames", push(0))
    observe = store("_root.frames", get("_root.frames") + push(1) + b"\x47")
    verify = require("_root.opened", 1) + require("_root.done", 2) + require("_root.closed", 1) if allowed else (
        require("_root.opened", 0) + require("_root.connectionCode", "NetConnection.Connect.Failed"))
    observe += when(equal("_root.frames", 100), verify)
    body = header + attributes + video + placement
    for actions in (setup, observe, b"\x81\x02\0\x01\0\x06"):
        body += tag(12, actions + b"\0") + tag(1)
    body += tag(0)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def main():
    """Use a local application peer and no second listener for the second play."""
    player, mode = sys.argv[1:]
    features = subprocess.check_output([player, "--version"])
    if b"rtmp_sessions=yes" not in features or (mode == "--jit" and b"jit_backend=available" not in features):
        return 77
    with socket.socket() as listener, tempfile.TemporaryDirectory() as output:
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(8)
        address = f"rtmp://localhost:{listener.getsockname()[1]}/live"
        failures = []

        def serve():
            """Complete real RTMP command and media exchanges on one accepted TCP stream."""
            try:
                accepted, _ = listener.accept()
                with accepted:
                    accepted.settimeout(6)
                    peer = Peer(accepted)
                    peer.handshake()
                    txn, connect = peer.command("connect")
                    if txn != 1 or b"\0\x03app" + amf_string("live") not in connect:
                        raise AssertionError(("wrong RTMP application", txn, connect))
                    send(accepted, 20, amf_string("_result") + amf_number(txn) + b"\x05\x03" +
                         b"\0\x04code" + amf_string("NetConnection.Connect.Success") + b"\0\0\x09")
                    peer.play(1, "first", aggregate=True)
                    peer.play(2, "second", start=-1)
                    if accepted.recv(1):
                        raise AssertionError("the application socket survived explicit close")
            except Exception as error:
                failures.append(error)

        swf = Path(output) / "session.swf"
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                   ALL_PROXY="http://127.0.0.1:1", NO_PROXY="")
        command = [player, mode, "--async-loads", "--rtmp-sessions", "--mute", "--fps", "100", "--frames", "240"]
        swf.write_bytes(movie(address, False))
        denied = subprocess.run([*command, str(swf)], env=env, capture_output=True, timeout=9)
        if denied.returncode:
            raise AssertionError(denied.stderr.decode(errors="replace"))
        worker = threading.Thread(target=serve, daemon=True)
        worker.start()
        swf.write_bytes(movie(address))
        result = subprocess.run([*command, "--rtmp-endpoint", address, str(swf)], env=env,
                                capture_output=True, timeout=12)
        worker.join(timeout=8)
        if result.returncode or worker.is_alive() or failures:
            raise AssertionError((result.stderr.decode(errors="replace"), failures))
    print("PASS one RTMP application connection, two streams, explicit close and endpoint admission")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
