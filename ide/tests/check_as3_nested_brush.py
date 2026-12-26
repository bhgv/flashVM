# Copyright (c) 2026 bhgv
"""Save and reopen a nested MovieClip with a brush and frame script in DesktopIDE.
Сохранить и заново открыть вложенный MovieClip с мазком и скриптом кадра в DesktopIDE.
"""

import argparse
import math
import os
from pathlib import Path
import shlex
import signal
import subprocess
from statistics import median
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from paired_as3_svg_scenes import NESTED


SCRIPT = 'trace("NESTED_BRUSH");'  # Exact AS2 fixture / Точный исходник AS2.
SHUTDOWN = "PASS MovieClip desktop: independent panes and acknowledged shutdown"
TIMING_METRICS = ("brush_contour_ms", "save_svg_ms", "test_movie_frame_ms")


# EN: Run the requested stage in the installed desktop. Return its log lines
# after checking the scenario and shutdown receipts. Time out the process group.
# RU: Выполнить этап в установленной IDE. Вернуть журнал после проверки сценария
# и подтверждения выхода. При тайм-ауте завершить группу процессов.
def replay(out, work, probe, mode, filename, stage, timeout, *, measure=False):
    assets = out / "desktop-ide-as3"
    command = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
               mode, "--window", "--", "--at", "/rpc", "--assets", assets, "--document", "/" + filename,
               "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(probe), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_LIBRARY_NESTED_BRUSH=stage)
    env.pop("FVM_MEASURE_NESTED_BRUSH", None)
    if measure:
        env["FVM_MEASURE_NESTED_BRUSH"] = "1"
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                          start_new_session=True, text=True) as process:
        try:
            output, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            output, _ = process.communicate()
            raise RuntimeError(f"{mode} nested brush {stage} timed out\n{output}") from None
    proof = {
        "save": "PASS nested brush and frame script saved",
        "reopen": "PASS reopened Pulse frame contained the exact AS2 script",
        "cancel": "PASS Cancel kept the pending nested brush and edited AS2",
        "save-close": "PASS saved both nested drafts before closing",
        "discard": "PASS closed the IDE without saving the nested drafts",
        "verify-save": "PASS reopened the saved nested brush and changed frame script",
        "verify-discard": "PASS reopened the original nested artwork and frame script",
    }[stage]
    expected = [SHUTDOWN, proof]
    if stage == "reopen":
        expected.extend(("PASS new artwork in the reopened clip supported Undo and Redo",
                         "PASS Test Movie ran the restored nested frame script"))
    log = output.splitlines()
    if process.returncode or any(marker not in log for marker in expected):
        raise RuntimeError(f"{mode} nested brush {stage} did not finish\n{output}")
    for marker in expected[1:]:
        print(f"{mode} {marker}", flush=True)
    return log


# EN: Read the exact authored rows, separate from the rendered SVG cover.
# RU: Прочитать авторские строки отдельно от обложки SVG.
def scene_rows(svg):
    scene = ElementTree.fromstring(svg).find("{*}metadata[@id='flashvm-scene-v1']")
    if scene is None or scene.text is None:
        raise RuntimeError("Nested brush SVG lost the scene metadata")
    return scene.text.splitlines()


# EN: Require one added brush and one script on the first key of Pulse.
# Removing those records must recover source, including Holder's reference.
# RU: Проверить один добавленный мазок и скрипт первого кадра Pulse.
# Остальные строки, включая ссылку Holder, должны совпасть с исходными.
def check_saved(svg, source, script=SCRIPT):
    rows = scene_rows(svg)
    original = scene_rows(source)
    begin = original.index("T|2|Pulse|1|pulse_link|100|60")
    first = original.index("K|1", begin)
    second = original.index("K|2", first)
    script_row = f"S|1|{script.encode().hex()}"
    if rows.count(script_row) != 1 or rows[begin + 1] != script_row:
        raise RuntimeError("The exact script did not attach to Pulse frame 1")
    rows.pop(begin + 1)
    brush = rows[second:second + 1]
    if (len(brush) != 1 or not brush[0].startswith("P|~|0|2382532|0|1|")
            or "M " not in brush[0] or not brush[0].rstrip().endswith("Z")
            or rows[:second] + rows[second + 1:] != original):
        raise RuntimeError("Expected one new blue closed contour on Pulse frame 1")


# EN: Exercise Save As and reopen in a fresh directory, verifying both SVGs and
# the script. Return the combined logs for an optional latency series.
# RU: Выполнить Save As и повторное открытие в новом каталоге, сверить оба SVG
# и скрипт. Вернуть общий журнал для необязательной серии замеров.
def round_trip(out, work, probe, mode, timeout, measure):
    work.mkdir()
    source = NESTED.encode()
    original = work / "Scene.svg"
    script_file = work / "BrushFrame.as2"
    original.write_bytes(source)
    script_file.write_text(SCRIPT, encoding="utf-8")
    save_log = replay(out, work, probe, mode, "Scene.svg", "save", timeout, measure=measure)
    saved = (work / "Saved.svg").read_bytes()
    check_saved(saved, source)
    if original.read_bytes() != source or script_file.read_text(encoding="utf-8") != SCRIPT:
        raise RuntimeError(f"{mode}: Save As changed the original SVG or imported script")
    script_file.unlink()
    original.unlink()
    reopen_log = replay(out, work, probe, mode, "Saved.svg", "reopen", timeout, measure=measure)
    if (work / "Saved.svg").read_bytes() != saved or list(work.glob("*.as2")):
        raise RuntimeError(f"{mode}: reopening changed the saved SVG or wrote a loose script")
    return save_log + reopen_log


# EN: Extract one nonnegative millisecond value per expected SDL marker.
# RU: Извлечь одно неотрицательное время в миллисекундах для каждой отметки SDL.
def timings(log, mode):
    results = {}
    for line in log:
        if line.startswith("NESTED_BRUSH_TIMING "):
            _, metric, elapsed = line.split()
            if metric not in TIMING_METRICS or metric in results or not elapsed.isdecimal():
                raise RuntimeError(f"{mode}: invalid or duplicate measurement {line!r}")
            results[metric] = int(elapsed)
    missing = set(TIMING_METRICS) - results.keys()
    if missing:
        raise RuntimeError(f"{mode}: missing measurements for {', '.join(sorted(missing))}")
    return results


# EN: Build the SDL input probe and exercise independent save/reopen pairs per mode.
# RU: Собрать ввод SDL и выполнить отдельные пары сохранения и открытия для обоих режимов.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=lambda path: Path(path).resolve())
    parser.add_argument("--timeout", type=int, default=90)
    parser.add_argument("--mode", action="append", choices=("no-jit", "jit"))
    parser.add_argument("--measure", action="store_true", help="report SDL response times for each mode")
    parser.add_argument("--repeats", type=int, help="pairs per mode (default: 3 with --measure, 1 otherwise)")
    args = parser.parse_args()
    repeats = args.repeats if args.repeats is not None else (3 if args.measure else 1)
    if repeats < 1:
        parser.error("--repeats must be a positive integer")
    with TemporaryDirectory(prefix="as3-nested-brush-") as directory:
        root = Path(directory)
        probe = root / "library.so"
        flags = shlex.split(subprocess.check_output(["sdl2-config", "--cflags"], text=True))
        driver = Path(__file__).with_name("paired-sdl-as3-library.c")
        subprocess.run(["cc", "-std=c99", "-shared", "-fPIC", *flags, driver, "-o", probe, "-ldl"], check=True)
        for option in args.mode or ("no-jit", "jit"):
            mode = "--" + option
            samples = {metric: [] for metric in TIMING_METRICS}
            for index in range(repeats):
                work = root / f"{option}-{index}"
                log = round_trip(args.out, work, probe, mode, args.timeout, args.measure)
                if args.measure:
                    for metric, elapsed in timings(log, mode).items():
                        samples[metric].append(elapsed)
            if args.measure:
                for metric, elapsed in samples.items():
                    p95 = sorted(elapsed)[math.ceil(repeats * 0.95) - 1]
                    print(f"{mode} {metric} samples={repeats} median={median(elapsed):.1f} p95={p95}", flush=True)


if __name__ == "__main__":
    main()
