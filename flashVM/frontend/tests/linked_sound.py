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
from child_loading import global_call, method_call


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


def loaded_movie(left, right, root_actions=b"", child_stop=False):
    """EN: Define sound 7 separately in each SWF.
    RU: Определить звук 7 независимо в каждом SWF.
    """
    start = tag(15, struct.pack("<HB", 7, 0x10))
    size = 22050 if root_actions or child_stop else 2205
    contents = b""
    if left or right:
        samples = struct.pack("<hh", left, right) * size
        contents = tag(14, struct.pack("<HBI", 7, 0x3F, size) + samples)
    if root_actions:
        contents += (start if left or right else b"") + tag(12, root_actions + b"\x00") + tag(1) * 8
        frames = 8
    elif child_stop:
        stop = tag(15, struct.pack("<HB", 7, 0x20))
        contents += start + tag(1) + stop + tag(12, b"\x07\x00") + tag(1)
        frames = 2
    else:
        contents += start + tag(12, b"\x07\x00") + tag(1)
        frames = 1
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, frames) + contents + tag(0)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def check_loaded_child(executable, root):
    """EN: Test late device startup and independent dictionaries through loadMovie.
    RU: Проверить поздний запуск устройства и независимые словари через loadMovie.
    """
    child_path = root / "loaded-child.swf"
    path = root / "loaded-root.swf"
    actions = method_call("_root", "createEmptyMovieClip", "target", 1)
    actions += push("speaker", "target") + b"\x1c" + push(1, "Sound") + b"\x40\x1d"
    actions += method("setVolume", 50)
    actions += global_call("loadMovie", "loaded-child.swf", "target")
    for mode in ("interpreter", "jit"):
        for root_left, child_stop in ((0, False), (11000, False), (11000, True)):
            path.write_bytes(loaded_movie(root_left, 0, actions))
            child_path.write_bytes(loaded_movie(0, -7000, child_stop=child_stop))
            trace = str(root / f"loaded-{mode}-{root_left}-{child_stop}")
            run = subprocess.run(
                [executable, "--" + mode, "--frames", "8", "--loads", "2",
                 "--finite-audio-tails", "--stats", str(path)],
                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                         SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
                capture_output=True, text=True, timeout=10,
            )
            if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
                break
            count = 1 + bool(root_left) + child_stop
            if run.returncode or "audio_device=1" not in run.stderr or f"sound_events={count}" not in run.stderr:
                raise AssertionError(run.stderr)
            with wave.open(trace + ".wav") as source:
                samples = source.readframes(source.getnframes())
            pairs = list(struct.iter_unpack("<hh", samples))
            left = [l_value for l_value, _ in pairs if l_value]
            right = [r_value for _, r_value in pairs if r_value]
            if left != ([root_left] * 24000 if root_left else []):
                raise AssertionError((mode, len(left), len(right), left[:5], right[:5], run.stderr))
            if child_stop:
                # The last samples can include the mixer's release ramp or already prepared PCM.
                if not 0 < len(right) < 12000 or right[0] != -3500 or not all(-3500 <= value < 0 for value in right):
                    raise AssertionError((mode, len(right), right[:5], right[-5:], run.stderr))
            elif right != [-3500] * 2400:
                raise AssertionError((mode, len(right), right[:5], right[-5:], run.stderr))
            if root_left and (root_left, -3500) not in pairs:
                raise AssertionError((mode, "sound IDs were not active concurrently", run.stderr))


def loaded_linked_movie(named_stop):
    """EN: Export the child's own sound, with optional named stop on its second frame.
    RU: Экспортировать звук дочернего фильма с необязательной остановкой по имени во втором кадре.
    """
    frames = 22050 if named_stop else 4410
    samples = struct.pack("<hh", 0, -8000) * frames
    contents = tag(14, struct.pack("<HBI", 7, 0x3F, frames) + samples)
    contents += tag(56, struct.pack("<HH", 1, 7) + b"bell\x00")
    actions = push("speaker", 0, "Sound") + b"\x40\x1d"
    actions += method("attachSound", "bell") + method("setVolume", 50) + on_complete() + method("start")
    contents += tag(12, actions + b"\x00") + tag(1)
    contents += tag(12, (method("stop", "bell") if named_stop else b"") + b"\x07\x00") + tag(1)
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, 2) + contents + tag(0)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def check_loaded_linked(executable, root):
    """EN: Check child linkage, natural completion and independent named stop through SDL PCM.
    RU: Проверить связывание, естественное завершение и независимую остановку по имени через PCM SDL.
    """
    child_path = root / "loaded-child.swf"
    path = root / "loaded-linked-root.swf"
    actions = method_call("_root", "createEmptyMovieClip", "target", 1)
    actions += global_call("loadMovie", "loaded-child.swf", "target")
    for mode in ("interpreter", "jit"):
        for root_left in (0, 11000):
            path.write_bytes(loaded_movie(root_left, 0, actions))
            child_path.write_bytes(loaded_linked_movie(bool(root_left)))
            trace = str(root / f"loaded-linked-{mode}-{root_left}")
            run = subprocess.run(
                [executable, "--" + mode, "--frames", "8", "--loads", "2",
                 "--finite-audio-tails", "--stats", str(path)],
                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                         SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
                capture_output=True, text=True, timeout=10,
            )
            if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
                break
            if run.returncode or "audio_device=1" not in run.stderr or "sound_events=2" not in run.stderr:
                raise AssertionError(run.stderr)
            with wave.open(trace + ".wav") as source:
                samples = source.readframes(source.getnframes())
            pairs = list(struct.iter_unpack("<hh", samples))
            left = [l_value for l_value, _ in pairs if l_value]
            right = [r_value for _, r_value in pairs if r_value]
            if root_left:
                if left != [root_left] * 24000 or not 0 < len(right) < 12000 or (root_left, -4000) not in pairs:
                    raise AssertionError((mode, len(left), len(right), run.stderr))
            elif left != [-4000] * 4800 or right != [-4000] * 4800:
                raise AssertionError((mode, len(left), len(right), run.stderr))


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
        check_loaded_child(executable, root)
        check_loaded_linked(executable, root)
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
