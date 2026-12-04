#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Exercise RTMP RPC, subscription status, publication and endpoint trust.
RU: Проверять вызовы RTMP, уведомления подписки, публикацию и доверие узлу.
"""
import errno
import os
from pathlib import Path
import socket
import ssl
import struct
import subprocess
import sys
import tempfile
import threading
import zlib

from async_loading import equal, get, when
from child_loading import method_call, push, require
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from rtmp_sessions import Peer, amf_number, amf_string, send
from smoke import rect, tag


def movie(endpoint, accepted, camera, publication):
    """EN: Chain asynchronous SWF operations. RU: Связать асинхронные операции SWF."""
    setup = make("_root.nc", "NetConnection")
    setup += store("_root.ns", get("_root.nc") + push(1, "NetStream") + b"\x40")
    if camera:
        setup += store("_root.camera", invoke("Camera", "get"))
        setup += invoke("_root.ns", "attachVideo", get("_root.camera")) + b"\x17"
    setup += make("_root.success", "Object") + make("_root.failure", "Object") + make("_root.finish", "Object")
    setup += store("_root.n", push(0)) + store("_root.closed", push(0)) + store("_root.calls", push(0))
    setup += handler("_root.success", "onResult", ("value",), require("value", 34) + require("_root.calls", 0) +
                     store("_root.calls", push(1)) +
                     invoke("_root.nc", "call", push("denied"), get("_root.failure")) + b"\x17")
    setup += handler("_root.failure", "onStatus", ("value",), require("value", "denied") + require("_root.calls", 1) +
                     method_call("_root.nc", "call", "FCSubscribe", 0, "demo"))
    subscribe = store("_root.subscription", get("info") + push("code") + b"\x4e")
    subscribe += require("_root.subscription", "NetStream.Play.Start")
    subscribe += method_call("_root.nc", "call", "FCUnsubscribe", 0, "demo")
    setup += handler("_root.nc", "onFCSubscribe", ("info",), subscribe)
    setup += handler("_root.nc", "onFCUnsubscribe", ("info",), method_call("_root.ns", "publish", "demo", publication))
    finish = require("value", 1) + method_call("_root.ns", "close")
    finish += store("_root.closed", push(1))
    setup += handler("_root.finish", "onResult", ("value",), finish)
    stream_status = store("_root.publish", get("info") + push("code") + b"\x4e")
    stream_status += when(equal("_root.publish", "NetStream.Publish.Start"),
                          method_call("_root.ns", "send", "note", 8) +
                          invoke("_root.nc", "call", push("done"), get("_root.finish")) + b"\x17")
    setup += handler("_root.ns", "onStatus", ("info",), stream_status)
    connection_status = store("_root.code", get("info") + push("code") + b"\x4e")
    connection_status += when(equal("_root.code", "NetConnection.Connect.Success"),
                              invoke("_root.nc", "call", push("echo"), get("_root.success"), push(17)) + b"\x17")
    setup += handler("_root.nc", "onStatus", ("info",), connection_status)
    setup += method_call("_root.nc", "connect", endpoint)
    observe = store("_root.n", get("_root.n") + push(1) + b"\x47")
    check = (require("_root.closed", 1) + require("_root.calls", 1) + method_call("_root.nc", "close")) if accepted else (
        require("_root.closed", 0) + require("_root.code", "NetConnection.Connect.Failed"))
    observe += when(equal("_root.n", 135), check)
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3) + tag(69, b"\x01\0\0\0")
    for actions in (setup, observe, b"\x81\x02\0\x01\0\x06"):
        body += tag(12, actions + b"\0") + tag(1)
    return b"FWS\x08" + struct.pack("<I", len(body) + 10) + body + tag(0)


def status(code):
    """EN: Encode one AMF status object. RU: Кодировать один объект статуса AMF."""
    return b"\x03\0\x04code" + amf_string(code) + b"\0\0\x09"


def application(sock, endpoint, camera, publication):
    """EN: Check complete wire exchanges. RU: Сверить полный обмен по протоколу."""
    peer = Peer(sock)
    peer.handshake()

    def reply(name, transaction, value, stream=0):
        send(sock, 20, amf_string(name) + amf_number(transaction) + b"\x05" + value, stream)

    txn, args = peer.command("connect")
    if txn != 1 or b"\0\x03app" + amf_string("live") not in args or amf_string(endpoint) not in args:
        raise AssertionError((txn, args))
    reply("_result", txn, status("NetConnection.Connect.Success"))
    echo, args = peer.command("echo")
    if echo < 2 or args != b"\x05" + amf_number(17):
        raise AssertionError((echo, args))
    reply("_result", echo, amf_number(34))
    denied, args = peer.command("denied")
    if denied == echo or args != b"\x05":
        raise AssertionError((denied, args))
    reply("_result", echo, amf_number(99))  # A duplicate result must be discarded.
    reply("_error", denied, amf_string("denied"))
    for subscribe, event in (("FCSubscribe", "onFCSubscribe"), ("FCUnsubscribe", "onFCUnsubscribe")):
        _, args = peer.command(subscribe)
        if args != b"\x05" + amf_string("demo"):
            raise AssertionError((subscribe, args))
        reply(event, 0, status("NetStream.Play.Start"))
    create, args = peer.command("createStream")
    if create <= 1 or create in (echo, denied) or args != b"\x05":
        raise AssertionError((create, args))
    reply("_result", create, amf_number(1))
    txn, args = peer.command("publish", 1)
    if txn or args != b"\x05" + amf_string("demo") + amf_string(publication):
        raise AssertionError((txn, args))
    reply("onStatus", 0, status("NetStream.Publish.Start"), 1)
    while True:
        kind, stream, payload = peer.packet()
        if kind == 18:
            if stream != 1 or payload != amf_string("note") + amf_number(8):
                raise AssertionError((kind, stream, payload))
            break
    done, args = peer.command("done")
    if args != b"\x05":
        raise AssertionError(args)
    if camera:
        while True:
            kind, stream, payload = peer.packet()
            if kind == 9:
                check_video(stream, payload)
                break
    reply("_result", done, amf_number(1))
    _, args = peer.command("deleteStream")
    if args != b"\x05" + amf_number(1) or sock.recv(1):
        raise AssertionError("publication or application remained open")


def check_video(stream, payload):
    """EN: Decode each ScreenVideo tile. RU: Декодировать блоки ScreenVideo."""
    if stream != 1 or len(payload) < 7 or payload[0] != 0x13:
        raise AssertionError((stream, payload[:7]))
    w, h = struct.unpack_from(">HH", payload, 1)
    width, height = w & 0xFFF, h & 0xFFF
    bw, bh = (w // 4096 + 1) * 16, (h // 4096 + 1) * 16
    if not (0 < width <= 1024 and 0 < height <= 1024):
        raise AssertionError((width, height))
    at = 5
    for y in range(0, height, bh):
        for x in range(0, width, bw):
            size = struct.unpack_from(">H", payload, at)[0]
            at += 2
            pixels = zlib.decompress(payload[at:at + size])
            if len(pixels) != min(bw, width - x) * min(bh, height - y) * 3:
                raise AssertionError("wrong decoded tile size")
            at += size
    if at != len(payload):
        raise AssertionError("unexpected trailing capture data")


def exercise(player, mode, directory, family, tls=None, trusted=None, hostname=None, accepted=True, camera=None):
    """EN: Run one granted endpoint. RU: Запустить один разрешённый адрес приложения."""
    with socket.socket(family) as listener:
        host = "::1" if family == socket.AF_INET6 else "127.0.0.1"
        listener.bind((host, 0))
        listener.listen(1)
        listener.settimeout(8)
        authority = hostname or (f"[{host}]" if family == socket.AF_INET6 else host)
        endpoint = f"{'rtmps' if tls else 'rtmp'}://{authority}:{listener.getsockname()[1]}/live"
        publication = "live" if camera else "append" if tls else "record"
        errors = []

        def serve():
            try:
                sock, _ = listener.accept()
                with sock:
                    sock.settimeout(5)
                    if tls:
                        try:
                            with tls.wrap_socket(sock, server_side=True) as secure:
                                if not accepted:
                                    raise AssertionError("TLS admitted an untrusted or mismatched certificate")
                                application(secure, endpoint, camera, publication)
                        except ssl.SSLError:
                            if accepted:
                                raise
                    else:
                        application(sock, endpoint, camera, publication)
            except Exception as problem:
                errors.append(problem)

        swf = directory / "commands.swf"
        swf.write_bytes(movie(endpoint, accepted, camera, publication))
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software")
        command = [player, mode, "--async-loads", "--rtmp-sessions", "--rtmp-endpoint", endpoint, "--mute",
                   "--fps", "100", "--frames", "180"]
        if trusted:
            command.extend(["--http-ca-file", str(trusted)])
        if camera:
            command.extend(["--camera", camera])
        worker = threading.Thread(target=serve, daemon=True)
        worker.start()
        result = subprocess.run([*command, str(swf)], env=env, capture_output=True, timeout=14)
        worker.join(timeout=9)
        if errors or worker.is_alive() or result.returncode:
            raise AssertionError((endpoint, accepted, result.stderr.decode(errors="replace"), errors))


def main():
    """EN: Select the socket test matrix. RU: Выбрать набор сетевых сценариев."""
    player, mode, transport, *details = sys.argv[1:]
    features = subprocess.check_output([player, "--version"])
    if b"rtmp_sessions=yes" not in features or (mode == "--jit" and b"jit_backend=available" not in features):
        return 77
    with tempfile.TemporaryDirectory() as output:
        directory = Path(output)
        if transport == "tls":
            if b"rtmp_tls=yes" not in features:
                return 77
            cert, key = directory / "ca.pem", directory / "server.key"
            subprocess.run([details[0], "req", "-x509", "-newkey", "rsa:2048", "-nodes", "-days", "1",
                            "-subj", "/CN=localhost", "-addext", "subjectAltName=DNS:localhost",
                            "-keyout", str(key), "-out", str(cert)], check=True, capture_output=True)
            tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
            tls.load_cert_chain(cert, key)
            exercise(player, mode, directory, socket.AF_INET, tls=tls, trusted=cert, hostname="localhost")
            exercise(player, mode, directory, socket.AF_INET, tls=tls, trusted=cert, accepted=False)
            exercise(player, mode, directory, socket.AF_INET, tls=tls, hostname="localhost", accepted=False)
        else:
            family = socket.AF_INET6 if transport == "ipv6" else socket.AF_INET
            camera = os.environ.get("FLASHVM_TEST_V4L2_DEVICE") if transport == "camera" else None
            if transport == "camera" and not camera:
                return 77
            try:
                exercise(player, mode, directory, family, camera=camera)
            except OSError as problem:
                if family == socket.AF_INET6 and problem.errno in (errno.EAFNOSUPPORT, errno.EADDRNOTAVAIL):
                    return 77
                raise
    print("PASS RTMP call success and error, subscriptions, publication and AMF0 data, " + transport)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
