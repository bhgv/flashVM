#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Record the PCM of independently clocked SWF child timelines.
RU: Запись PCM из дочерних шкал SWF с независимым воспроизведением.
"""
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import wave

from child_loading import global_call, method_call, push
from async_loading import equal, when
from smoke import rect, tag

SOURCE_RATE = 22050  # SWF sound header clock.
OUTPUT_RATE = 48000  # Desktop S16 clock.
BLOCKS = (((4000, 8000), 411), ((10000, 5000), 973), ((-8000, 6000), 491))
MONO_CODES = (153, 184, 105)  # Offset-binary samples in the SWF's native PCM format.


def actions(code):
    """EN: Add one terminated action tag. RU: Добавить завершённый тег действий."""
    return tag(12, code + b"\x00")


def timeline(frames):
    """EN: Pack the supplied frames and an End tag. RU: Уложить кадры и тег End."""
    return b"".join(frame + tag(1) for frame in frames) + tag(0)


def movie(frames):
    """EN: Construct one canonical SWF 8 fixture. RU: Собрать проверочный SWF 8."""
    body = rect(0, 640, 0, 640) + struct.pack("<HH", 12 * 256, len(frames)) + timeline(frames)
    return b"FWS\x08" + struct.pack("<I", len(body) + 8) + body


def audio_frames(mono=False):
    """EN: Different lengths expose a discontinuous conversion phase at block boundaries.
    RU: Разная длина выявляет сброс фазы передискретизации на границах блоков.
    """
    if mono:
        frames = [tag(19, bytes([code]) * length) for code, (_, length) in zip(MONO_CODES, BLOCKS)]
        header = struct.pack("<BBH", 0x08, 0x08, 800)
    else:
        frames = [tag(19, struct.pack("<hh", *pair) * length) for pair, length in BLOCKS]
        header = struct.pack("<BBH", 0x0B, 0x3B, 800)
    frames[0] = tag(45, header) + frames[0] + actions(push("_root.streamReady", 1) + b"\x1d")
    return frames + [b"", actions(b"\x07"), b""]


def set_volume(target="track", controller="controller"):
    """EN: Set the target clip's volume to half. RU: Уменьшить громкость клипа вдвое."""
    return push(controller, target) + b"\x1c" + push(1, "Sound") + b"\x40\x1d" + \
        method_call(controller, "setVolume", 50)


def fixture(kind):
    """EN: Build a root that places or loads a child and optionally controls its playhead.
    RU: Построить корень, размещающий или загружающий дочерний клип и управляющий его шкалой.
    """
    frames = [b""] * 8
    if kind in ("embedded", "mixed"):
        child = audio_frames()
        frames[0] = tag(39, struct.pack("<HH", 9, len(child)) + timeline(child))
        frames[0] += tag(26, b"\x26" + struct.pack("<HH", 1, 9) + b"\x00track\x00") + actions(set_volume())
        if kind == "mixed":
            base = tag(45, struct.pack("<BBH", 0x0B, 0x3B, 450))
            frames[0] = base + tag(19, struct.pack("<hh", 700, 0) * 450) + frames[0]
    elif kind == "subtree":
        code = method_call("_root", "createEmptyMovieClip", "bus", 1)
        code += method_call("bus", "createEmptyMovieClip", "track", 1)
        code += set_volume("bus", "parentController") + set_volume("bus.track")
        code += global_call("loadMovie", "stream.swf", "bus.track")
        frames[0] = actions(code)
        control = push("_root.streamReady", 2) + b"\x1d" + method_call("parentController", "setPan", 100)
        frames[1:] = [actions(when(equal("_root.streamReady", 1), control))] * (len(frames) - 1)
    else:
        code = method_call("_root", "createEmptyMovieClip", "track", 1) + set_volume()
        name = {"held-unload": "held-stream.swf", "mono": "mono-stream.swf"}.get(kind, "stream.swf")
        frames[0] = actions(code + global_call("loadMovie", name, "track"))
        stop = method_call("track", "stop")
        unload = stop + global_call("unloadMovie", "track")
        control = {"pause": stop, "seek": method_call("track", "gotoAndPlay", 3),
                   "gain": method_call("controller", "setVolume", 25), "unload": unload, "held-unload": unload}
        if kind in control:
            code = when(equal("_root.streamReady", 1), push("_root.streamReady", 2) + b"\x1d" + control[kind])
            if kind == "pause":
                resume = push("_root.streamReady", 3) + b"\x1d" + method_call("track", "play")
                code = when(equal("_root.streamReady", 2), resume) + code
            frames[1:] = [actions(code)] * (len(frames) - 1)
    return movie(frames)


def expected(blocks, pending=False, divisor=2):
    """EN: Independently compute the bounded linear conversion of authored PCM and clip gain.
    RU: Независимо вычислить линейную передискретизацию PCM и громкость клипа.
    """
    samples = [pair for pair, length in blocks for _ in range(length)]
    count = ((len(samples) - pending) * OUTPUT_RATE + SOURCE_RATE - 1) // SOURCE_RATE
    result = []
    for frame in range(count):
        index, fraction = divmod(frame * SOURCE_RATE, OUTPUT_RATE)
        left, right = samples[index], samples[min(index + 1, len(samples) - 1)]
        result.append(tuple(int((a * (OUTPUT_RATE - fraction) + b * fraction) / (divisor * OUTPUT_RATE))
                            for a, b in zip(left, right)))
    return result


def check(executable, root):
    """EN: Verify exact active child PCM under normal, paused, seek and unload playback.
    RU: Сверить точный PCM дочернего клипа при воспроизведении, паузе, переходе и выгрузке.
    """
    (root / "stream.swf").write_bytes(movie(audio_frames()))
    held = audio_frames()
    held[0] += actions(b"\x07")
    (root / "held-stream.swf").write_bytes(movie(held))
    (root / "mono-stream.swf").write_bytes(movie(audio_frames(mono=True)))
    path = root / "child-stream-root.swf"
    for mode in ("interpreter", "jit"):
        for kind in ("embedded", "mixed", "loaded", "mono", "gain", "subtree", "pause", "seek", "unload", "held-unload"):
            path.write_bytes(fixture(kind))
            trace = str(root / f"child-stream-{mode}-{kind}")
            run = subprocess.run(
                [executable, "--" + mode, "--frames", "8", "--loads", "2", "--finite-audio-tails", "--stats", str(path)],
                env=dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software",
                         SDL_AUDIODRIVER="dummy", FVM_AUDIO_TRACE=trace),
                capture_output=True, text=True, timeout=10,
            )
            if mode == "jit" and "requested JIT backend unavailable" in run.stderr:
                break
            if run.returncode or "audio_device=1" not in run.stderr:
                raise AssertionError((mode, kind, run.stderr))
            with wave.open(trace + ".wav") as source:
                samples = source.readframes(source.getnframes())
            pairs = [pair for pair in struct.iter_unpack("<hh", samples) if pair != (0, 0)]
            if kind == "mixed":
                if [right for _, right in pairs if right] != [right for _, right in expected(BLOCKS)]:
                    raise AssertionError((mode, kind, "stream mix changed the child channel", run.stderr))
                if (2700, 4000) not in pairs or (700, 0) not in pairs:
                    raise AssertionError((mode, kind, "missing mixed or root-only PCM", run.stderr))
                continue
            if kind in ("seek", "unload"):
                target = expected(BLOCKS[:1], pending=True)
                if kind == "seek":
                    target += expected(BLOCKS[2:])
            elif kind == "held-unload":
                target = []
            elif kind == "gain":
                target = expected(BLOCKS[:1], pending=True)
                target += expected(BLOCKS, divisor=4)[len(target):]
            elif kind == "subtree":
                target = expected(BLOCKS[:1], pending=True, divisor=4)
                target += [(0, right) for _, right in expected(BLOCKS, divisor=4)[len(target):]]
            elif kind == "mono":
                mono = [(((code - 128) * 256,) * 2, length) for code, (_, length) in zip(MONO_CODES, BLOCKS)]
                target = [pair for pair in expected(mono) if pair != (0, 0)]
            else:
                target = expected(BLOCKS)
            if pairs != target:
                different = next((i for i, pair in enumerate(zip(pairs, target)) if pair[0] != pair[1]), None)
                raise AssertionError((mode, kind, len(pairs), len(target), different, run.stderr))


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="flashvm-child-stream-") as directory:
        check(sys.argv[1], Path(directory))
