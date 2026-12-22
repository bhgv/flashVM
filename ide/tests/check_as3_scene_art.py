# Copyright (c) 2026 bhgv
"""Verify direct timeline drawing and its saved keys in the installed IDE.
Проверить рисование на таймлайне и сохранённые ключи в установленной IDE.
"""
import argparse
import os
from pathlib import Path
import shlex
import signal
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_as3_desktop_camera import MIXED_KEYS


# EN: Split the saved metadata into its original and newly authored path rows.
# RU: Разделить метаданные на исходные и вновь нарисованные контуры.
def verify(path):
    source = ElementTree.fromstring(MIXED_KEYS).find("{*}metadata").text.splitlines()
    result = ElementTree.parse(path).find("{*}metadata").text.splitlines()
    nested = result.index("L|Child|1") + 2
    if not result[nested].startswith("P|~|0|") or result[nested + 1] != "E|3":
        raise RuntimeError("drawing did not stay in the applied MovieClip key")
    base = result.index("L|Backdrop|1")
    actor = result.index("L|Actor|1")
    sample = result.index("K|3|1")
    guard = result.index("L|Guide|0")
    held = result[base:actor]
    new = result[sample:result.index("K|4", sample)]
    if len(held) != 4 or held[1] != "K|1" or not held[-1].startswith("P|~|0|"):
        raise RuntimeError(f"rectangle changed the wrong held key: {held}")
    if len(new) != 5 or " C " not in new[3] or " C " not in new[4] or new[4].rstrip().endswith(" Z"):
        raise RuntimeError(f"sampled key lost the ellipse or open cubic pen path: {new}")
    if not new[1].startswith("P|current|0|") or not new[2].startswith("P|badge|2|"):
        raise RuntimeError(f"sampled key flattened or reordered the original artwork: {new}")
    if result[guard:] != source[source.index("L|Guide|0"):] or (
            result[:nested] + result[nested + 1:base] != source[:source.index("L|Backdrop|1")]):
        raise RuntimeError("drawing changed a hidden layer or the library and frame metadata")
    untouched = result[:nested] + result[nested + 1:base + 3] + result[actor:sample] + result[sample + len(new):]
    if untouched != source:
        raise RuntimeError("another key changed or the attempt on a locked layer added a path")
    return result


# EN: Replay real SDL gestures in two installed engine modes, and compare the saved scene rows.
# RU: Воспроизвести реальные жесты SDL в двух режимах и сравнить строки сохранённой сцены.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--timeout", type=int, default=70)
    args = parser.parse_args()
    out = args.out.resolve()
    assets = out / "desktop-ide-as3"
    with TemporaryDirectory(prefix="scene-art-") as directory:
        work = Path(directory)
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        source = Path(__file__).with_name("paired-sdl-as3-scene-art.c")
        library = work / "scene-art.so"
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, source, "-o", library, "-ldl"], check=True)
        env = dict(os.environ, LD_PRELOAD=str(library), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
        drawing = work / "Scene.svg"
        transcript = work / "desktop.log"
        baseline = None
        for mode in ("--no-jit", "--jit"):
            drawing.write_text(MIXED_KEYS, encoding="utf-8")
            command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
                       mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/Scene.svg",
                       "--", "--native-spawn", mode, assets / "desktop-paired.dis")
            with transcript.open("w") as log, subprocess.Popen(
                    command, cwd=work, env=env, stdout=log, stderr=subprocess.STDOUT,
                    start_new_session=True) as process:
                try:
                    process.wait(timeout=args.timeout)
                except subprocess.TimeoutExpired:
                    os.killpg(process.pid, signal.SIGKILL)
                    process.wait()
                    raise RuntimeError(f"{mode} scene art replay timed out\n{transcript.read_text()}") from None
                report = transcript.read_text()
                if process.returncode or "PASS MovieClip desktop: independent panes and acknowledged shutdown" not in report:
                    raise RuntimeError(f"{mode} scene art replay failed\n{report}")
            result = verify(drawing)
            if baseline is not None and result != baseline:
                raise RuntimeError("the two execution modes saved different scene metadata")
            baseline = result
            print(f"PASS {mode} authored the held and sampled keys with native SDL", flush=True)


if __name__ == "__main__":
    main()
