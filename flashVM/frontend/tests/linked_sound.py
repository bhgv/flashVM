#!/usr/bin/env python3
"""Play an exported SWF Sound through the desktop producer and inspect its PCM."""
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import wave

from smoke import rect, tag


def push(*values):
    payload = b"".join(
        b"\x00" + value.encode("ascii") + b"\x00"
        if isinstance(value, str) else b"\x07" + struct.pack("<i", value)
        for value in values
    )
    return b"\x96" + struct.pack("<H", len(payload)) + payload


def method(name, *args):
    return push(*reversed(args), len(args), "speaker") + b"\x1c" + push(name) + b"\x52\x17"


def setting(target, name, value):
    return push(target) + b"\x1c" + push(name, value) + b"\x4f"


def on_complete():
    # Clear the callback before restarting, route the right input into the left output.
    code = push("speaker") + b"\x1c" + push("onSoundComplete") + b"\x96\x01\x00\x03\x4f"
    code += push("routing", 0, "speaker") + b"\x1c" + push("getTransform") + b"\x52\x1d"
    code += setting("routing", "ll", 0) + setting("routing", "lr", 100) + setting("routing", "rr", 0)
    code += push("routing") + b"\x1c" + push(1, "speaker") + b"\x1c" + push("setTransform") + b"\x52\x17"
    code += method("start") + b"\x00"
    header = b"\x00\x00\x00" + struct.pack("<H", len(code))
    function = b"\x9b" + struct.pack("<H", len(header)) + header + code
    return push("speaker") + b"\x1c" + push("onSoundComplete") + function + b"\x4f"


def movie():
    frames = 4410
    samples = struct.pack("<hh", 10000, -3000) * frames
    contents = tag(14, struct.pack("<HBI", 7, 0x3F, frames) + samples)
    contents += tag(56, struct.pack("<HH", 1, 7) + b"bell\x00")
    actions = push("speaker", 0, "Sound") + b"\x40\x1d"
    actions += method("attachSound", "bell") + method("setVolume", 50)
    actions += method("setPan", -100) + on_complete() + method("start", 0, 2) + b"\x00"
    contents += tag(12, actions) + tag(1) * 8 + tag(0)
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, 8) + contents
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def child_movie():
    """EN: Place a sprite with its own timeline StartSound and render a root event separately.
    RU: Разместить спрайт со своим StartSound и отдельно воспроизвести корневое событие.
    """
    frames = 2205
    samples = struct.pack("<hh", 10000, -3000) * frames
    contents = tag(14, struct.pack("<HBI", 7, 0x3F, frames) + samples)
    start = tag(15, struct.pack("<HB", 7, 0))
    sprite = struct.pack("<HH", 9, 1) + start + tag(1) + tag(0)
    contents += tag(39, sprite)
    contents += tag(26, b"\x26" + struct.pack("<HH", 1, 9) + b"\x00track\x00")
    actions = push("speaker", "track") + b"\x1c" + push(1, "Sound") + b"\x40\x1d"
    actions += method("setVolume", 50)
    actions += push("speaker", "track") + b"\x1c" + push(1, "Sound") + b"\x40\x1d"
    actions += method("setPan", -100) + b"\x00"
    contents += tag(12, actions) + tag(1) * 2 + start + tag(1) * 4 + tag(0)
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, 6) + contents
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def check_child(executable, root):
    """EN: Compare queued PCM from the sprite and its unchanged root sibling.
    RU: Сверить PCM спрайта и его неизменённого корневого соседа.
    """
    path = root / "child.swf"
    path.write_bytes(child_movie())
    for mode in ("interpreter", "jit"):
        trace = str(root / ("child-" + mode))
        run = subprocess.run(
            [executable, "--" + mode, "--frames", "6", "--finite-audio-tails", "--stats", str(path)],
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                     SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
            capture_output=True, text=True, timeout=10,
        )
        if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
            continue
        if run.returncode or "audio_device=1" not in run.stderr or "sound_events=2" not in run.stderr:
            raise AssertionError(run.stderr)
        with wave.open(trace + ".wav") as source:
            samples = source.readframes(source.getnframes())
        audible = [pair for pair in struct.iter_unpack("<hh", samples) if pair != (0, 0)]
        if audible != [(5000, 0)] * 2400 + [(10000, -3000)] * 2400:
            raise AssertionError((mode, len(audible), audible[:5], audible[-5:], run.stderr))


def main(executable):
    with tempfile.TemporaryDirectory(prefix="flashvm-linked-sound-") as directory:
        root = Path(directory)
        path = root / "linked.swf"
        path.write_bytes(movie())
        for mode, bound, options in (("interpreter", 8, ()), ("jit", 8, ()),
                                     ("interpreter", 1, ("--finite-audio-tails",))):
            trace = str(root / (mode + "-" + str(bound)))
            run = subprocess.run(
                [executable, "--" + mode, "--frames", str(bound), "--stats", *options, str(path)],
                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                         SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
                capture_output=True, text=True, timeout=10,
            )
            if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
                continue
            if run.returncode or "audio_device=1" not in run.stderr or "sound_events=2" not in run.stderr:
                raise AssertionError(run.stderr)
            stats = re.search(rf"frames={bound} native=(\d+) interpreter=(\d+)", run.stderr)
            if not stats or (int(stats[1]) > 0) != (mode == "jit"):
                raise AssertionError(run.stderr)
            with wave.open(trace + ".wav") as source:
                if (source.getnchannels(), source.getsampwidth(), source.getframerate()) != (2, 2, 48000):
                    raise AssertionError(source.getparams())
                samples = source.readframes(source.getnframes())
            audio = [pair for pair in struct.iter_unpack("<hh", samples) if pair != (0, 0)]
            if audio != [(5000, 0)] * 9600 + [(-1500, 0)] * 4800:
                raise AssertionError((mode, len(audio), audio[:5], audio[-5:], run.stderr))
        check_child(executable, root)
        muted = subprocess.run(
            [executable, "--interpreter", "--mute", "--frames", "4", "--stats", str(path)],
            env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                     SDL_AUDIODRIVER="nonexistent"),
            capture_output=True, text=True, timeout=10,
        )
        if muted.returncode or "audio_device=0" not in muted.stderr:
            raise AssertionError(muted.stderr)


if __name__ == "__main__":
    main(sys.argv[1])
