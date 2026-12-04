#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Observe SDL microphone PCM, capture lifetimes and RTMP audio/video timing.
RU: Проверять PCM микрофона SDL, границы захвата и метки RTMP звука и видео.
"""
import os
from pathlib import Path
import select
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time

from async_loading import equal, get, when
from child_loading import method_call, push, require
from data_object_loading import make
from movie_loader_class import handler, invoke, store
from rtmp_commands import check_video, status
from rtmp_loopback import require_flag
from rtmp_sessions import Peer, amf_number, amf_string, send
from smoke import rect, tag

PCM = (5000, -6000, 25000, -25000)
LOUD = (7500, -9000, 32767, -32768)


def movie(base, allowed, camera):
    """EN: Build a SWF8 capture and detach scenario. RU: Собрать сценарий захвата SWF8."""
    setup = store("_root.mic", invoke("Microphone", "get"))
    setup += store("_root.devices", get("Microphone.names.length"))
    setup += require("_root.devices", int(allowed))
    setup += store("_root.kind", get("_root.mic") + b"\x44")
    setup += require("_root.kind", "object" if allowed else "null")
    observe = b""
    if allowed:
        setup += require("_root.mic.name", "default") + require("_root.mic.index", 0)
        setup += require("_root.mic.rate", 11) + require("_root.mic.gain", 50) + require_flag("_root.mic.muted", 1)
        setup += method_call("_root.mic", "setRate", 44) + require("_root.mic.rate", 44)
        setup += method_call("_root.mic", "setGain", 75) + method_call("_root.mic", "setSilenceLevel", 0)
        setup += handler("_root.mic", "onStatus", ("info",), store("_root.capture", get("info") + push("code") + b"\x4e"))
        setup += handler("_root.mic", "onActivity", ("active",), store("_root.activity", get("active") + b"\x4a"))
        setup += make("_root.nc", "NetConnection")
        setup += store("_root.ns", get("_root.nc") + push(1, "NetStream") + b"\x40")
        setup += invoke("_root.ns", "attachAudio", get("_root.mic")) + b"\x17"
        if camera:
            setup += store("_root.camera", invoke("Camera", "get"))
            setup += invoke("_root.ns", "attachVideo", get("_root.camera")) + b"\x17"
        for responder in ("micStart", "micStop", "micResume"):
            setup += make("_root." + responder, "Object")

        def call(name, responder):
            return invoke("_root.nc", "call", push(name), get("_root." + responder)) + b"\x17"

        capture_ready = require("_root.capture", "Microphone.Unmuted") + require("_root.activity", 1)
        detached = capture_ready + invoke("_root.ns", "attachAudio", b"\x96\x01\x00\x02") + b"\x17"
        detached += call("micDetached", "micStop")
        setup += handler("_root.micStart", "onResult", ("result",), detached)
        resumed = require("_root.capture", "Microphone.Muted") + require("_root.activity", 0)
        resumed += method_call("_root.mic", "setRate", 22) + method_call("_root.mic", "setGain", 50)
        resumed += invoke("_root.ns", "attachAudio", get("_root.mic")) + b"\x17" + call("micResumed", "micResume")
        setup += handler("_root.micStop", "onResult", ("result",), resumed)
        finish = capture_ready + require("_root.mic.rate", 22) + require("_root.mic.gain", 50)
        finish += method_call("_root.ns", "close") + store("_root.finished", push(1))
        setup += handler("_root.micResume", "onResult", ("result",), finish)
        status_value = get("info") + push("code") + b"\x4e"
        setup += handler("_root.ns", "onStatus", ("info",), store("_root.streamCode", status_value) +
                         when(equal("_root.streamCode", "NetStream.Publish.Start"), call("micStart", "micStart")))
        setup += handler("_root.nc", "onStatus", ("info",), store("_root.connectionCode", status_value) +
                         when(equal("_root.connectionCode", "NetConnection.Connect.Success"),
                              method_call("_root.ns", "publish", "camera", "live")))
        setup += store("_root.n", push(0)) + store("_root.finished", push(0))
        setup += method_call("_root.nc", "connect", base)
        observe = store("_root.n", get("_root.n") + push(1) + b"\x47")
        observe += when(equal("_root.n", 170), require("_root.finished", 1) + method_call("_root.nc", "close"))
    data = rect(0, 640, 0, 640) + struct.pack("<HH", 24 * 256, 3) + tag(69, b"\x01\0\0\0")
    for actions in (setup, observe, b"\x81\x02\0\x01\0\x06"):
        data += tag(12, actions + b"\0") + tag(1)
    return b"FWS\x08" + struct.pack("<I", len(data) + 10) + data + tag(0)


def track(peer, rate, rate_byte, tones, camera):
    """EN: Verify samples and their clock. RU: Сверить отсчёты и их временную шкалу."""
    first = latest = None
    frames = 0
    images = []
    while frames < rate // 3 or (camera and len(images) < 3):
        kind, stream, payload = peer.packet()
        if kind == 8:
            if stream != 1 or len(payload) < 3 or payload[0] != rate_byte:
                raise AssertionError(("PCM FLV header", stream, payload[:5]))
            samples = struct.unpack("<" + "h" * ((len(payload) - 1) // 2), payload[1:])
            if not set(samples) <= set(tones):
                raise AssertionError(("PCM samples after gain", set(samples), tones))
            if first is None:
                first = peer.timestamp
            offset = peer.timestamp - first - 1000 * frames / rate
            if abs(offset) > 2:
                raise AssertionError(("PCM timestamp drift in ms", offset, frames, rate))
            frames += len(samples)
            latest = first + 1000 * frames / rate
        elif kind == 9:
            if not images:
                check_video(stream, payload)
            images.append(peer.timestamp)
        elif kind == 20:
            raise AssertionError(("unexpected command during publication", payload))
    if camera and not any(first <= stamp <= latest for stamp in images):
        raise AssertionError(("camera timestamps must overlap microphone timestamps", first, latest, images))
    return first, latest


def application(sock, camera):
    """EN: Synchronize control and media over one TCP session. RU: Сверить команды и медиа одной сессии."""
    peer = Peer(sock)
    peer.handshake()

    def reply(name, transaction, value, stream=0):
        send(sock, 20, amf_string(name) + amf_number(transaction) + b"\x05" + value, stream)

    connect, _ = peer.command("connect")
    reply("_result", connect, status("NetConnection.Connect.Success"))
    create, _ = peer.command("createStream")
    reply("_result", create, amf_number(1))
    _, args = peer.command("publish", 1)
    if args != b"\x05" + amf_string("camera") + amf_string("live"):
        raise AssertionError(args)
    reply("onStatus", 0, status("NetStream.Publish.Start"), 1)
    started, _ = peer.command("micStart")
    _, last = track(peer, 44100, 0x3E, LOUD, camera)
    reply("_result", started, amf_number(1))

    stopped, _ = peer.command("micDetached")
    waiting = time.monotonic() + 0.25
    video = False
    while time.monotonic() < waiting:
        if not select.select([sock], [], [], max(0, waiting - time.monotonic()))[0]:
            break
        kind, _, _ = peer.packet()
        if kind == 8:
            raise AssertionError("microphone audio remained queued after detach")
        video = video or kind == 9
    if camera and not video:
        raise AssertionError("camera must continue independently of the microphone")
    reply("_result", stopped, amf_number(1))

    resumed, _ = peer.command("micResumed")
    first, _ = track(peer, 22050, 0x3A, PCM, camera)
    if first < last + 100:
        raise AssertionError(("audio reused an earlier capture clock after restart", last, first))
    reply("_result", resumed, amf_number(1))
    _, args = peer.command("deleteStream")
    if args != b"\x05" + amf_number(1) or sock.recv(1):
        raise AssertionError("publication or application remained open")


def main():
    """EN: Run with deterministic SDL input. RU: Запустить воспроизводимый вход SDL."""
    player, mode, *options = sys.argv[1:]
    camera = os.environ.get("FLASHVM_TEST_V4L2_DEVICE") if options == ["camera"] else None
    if options == ["camera"] and not camera:
        return 77
    features = subprocess.check_output([player, "--version"])
    if b"rtmp_microphone=yes" not in features or (mode == "--jit" and b"jit_backend=available" not in features):
        return 77
    with tempfile.TemporaryDirectory() as output, socket.socket() as listener:
        directory = Path(output)
        samples = directory / "pcm.raw"
        samples.write_bytes(struct.pack("=4h", *PCM) * 44100)
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", SDL_AUDIODRIVER="disk",
                   SDL_DISKAUDIOFILEIN=str(samples))
        listed = subprocess.run([player, "--list-microphones"], env=env, capture_output=True, timeout=5)
        if listed.returncode:
            return 77
        listener.bind(("127.0.0.1", 0))
        listener.listen(1)
        listener.settimeout(7)
        base = f"rtmp://127.0.0.1:{listener.getsockname()[1]}/live"
        swf = directory / "mic.swf"
        command = [player, mode, "--mute", "--async-loads", "--rtmp-sessions", "--fps", "100"]
        swf.write_bytes(movie(base, False, False))
        invalid = subprocess.run([player, mode, "--mute", "--microphone", "default", str(swf)], env=env,
                                 capture_output=True, timeout=6)
        if not invalid.returncode or b"--microphone requires --async-loads and --rtmp-sessions" not in invalid.stderr:
            raise AssertionError(("capture grant escaped the local RTMP profile", invalid.stderr))
        denied = subprocess.run([*command, "--frames", "3", str(swf)], env=env, capture_output=True, timeout=6)
        if denied.returncode:
            raise AssertionError(denied.stderr.decode(errors="replace"))
        swf.write_bytes(movie(base, True, camera))
        failures = []

        def serve():
            try:
                client, _ = listener.accept()
                with client:
                    client.settimeout(5)
                    application(client, camera)
            except Exception as error:
                failures.append(error)

        worker = threading.Thread(target=serve, daemon=True)
        worker.start()
        args = ["--camera", camera] if camera else []
        result = subprocess.run([*command, "--microphone", "default", "--frames", "220", *args, str(swf)],
                                env=env, capture_output=True, timeout=13)
        worker.join(timeout=8)
        if result.returncode or worker.is_alive() or failures:
            raise AssertionError((result.stderr.decode(errors="replace"), failures))
    print("PASS live PCM capture, gain, timestamps, detach, rate change and resume" + (" with camera" if camera else ""))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
