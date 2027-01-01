# Copyright (c) 2026 bhgv
"""Replay source tabs in the installed AS3 desktop in both execution modes.
Проверить вкладки исходников в установленной IDE AS3 в обоих режимах.
"""
import argparse
import math
import os
from pathlib import Path
import re
import signal
from statistics import median
import subprocess
from tempfile import TemporaryDirectory

from check_as3_desktop_camera import MIXED_KEYS
from check_as3_library import prepare_model


# EN: GC counters cover dispatch intervals. Report deltas logged between two
# selections separately because they can overlap the measured presentation.
# RU: Счётчики GC относятся к проходам диспетчера. Отдельно вывести прирост
# между соседними выборами вкладки, он может перекрывать этапы показа.
def report_slowest_switch(report, mode, peak):
    elapsed, selection, outside, capture, submit, worker, ready, sdl, hit = peak
    interval = report.split(f"Project tab selection {selection - 1} ", 1)[1]
    interval = interval.split(f"Project tab selection {selection} ", 1)[0]
    counters = []
    for phase in ("CAPTURE", "ACCEPT"):
        prefix = f"FVM_PAIRED_GC_{phase} ms="
        values = re.findall(rf"^{prefix}([\d.]+) ", interval, re.MULTILINE)
        value = f"{sum(map(float, values)):.3f}" if prefix in report else "unobserved"
        counters.append(f"gc_{phase.lower()}_ms={value}")
    print(f"{mode} slowest_selection={selection} peak_ms={elapsed:.3f} bitmap={hit} "
          f"outside_ms={outside:.3f} capture_ms={capture:.3f} submit_ms={submit:.3f} "
          f"worker_ms={worker:.3f} ready_ms={ready:.3f} sdl_ms={sdl:.3f} " + " ".join(counters), flush=True)


# EN: Each click is sent from the previous presentation. Associate owner work
# with the following selection, including multiple turns before one capture.
# RU: Щелчок отправляется из предыдущего показа. Отнести проходы владельца
# к следующему выбору, включая несколько проходов перед одним захватом.
def measure_owner(report, mode, selections, peak_selection=None):
    if "FVM_PAIRED_OWNER " not in report:
        return
    pattern = re.compile(r"^FVM_PAIRED_OWNER start=([\d.]+) input=([\d.]+) input_cpu=([-\d.]+) "
                         r"dispatch=([\d.]+) dispatch_cpu=([-\d.]+) publish=([\d.]+) publish_cpu=([-\d.]+)$",
                         re.MULTILINE)
    samples = []
    intervals = report.split("Project tab selection ")
    for previous, current in zip(intervals, intervals[1:]):
        index = int(current.split(" ", 1)[0])
        if index <= 2 or index > selections:
            continue
        frame = re.search(r"^FVM_PAIRED_FRAME ([\d.]+) ", current, re.MULTILINE)
        if not frame:
            continue
        start = float(frame[1])
        turns = [tuple(map(float, row)) for row in pattern.findall(previous) if float(row[0]) <= start]
        if turns:
            cpu = sum(row[2] for row in turns) if all(row[2] >= 0 for row in turns) else -1
            samples.append((sum(row[1] for row in turns), cpu, sum(row[3] for row in turns),
                            sum(row[5] for row in turns), start - turns[0][0], index))
    if samples:
        # EN: The longest frame and the longest input turn can be different clicks.
        # RU: Максимумы полного кадра и обработки ввода могут прийтись на разные щелчки.
        ordered = sorted(row[0] for row in samples)
        p95 = ordered[math.ceil(len(ordered) * .95) - 1]
        p99 = ordered[math.ceil(len(ordered) * .99) - 1]
        elapsed, cpu, dispatch, publish, span, index = max(samples)
        print(f"{mode} owner_samples={len(samples)}/{selections - 2} "
              f"median_input_ms={median(ordered):.3f} p95_input_ms={p95:.3f} p99_input_ms={p99:.3f} "
              f"slowest_input_selection={index} "
              f"input_ms={elapsed:.3f} input_cpu_ms={cpu:.3f} dispatch_ms={dispatch:.3f} "
              f"publish_ms={publish:.3f} owner_to_capture_ms={span:.3f}", flush=True)
        for elapsed, cpu, dispatch, publish, span, index in samples:
            if index == peak_selection:
                print(f"{mode} peak_selection={index} peak_input_ms={elapsed:.3f} peak_input_cpu_ms={cpu:.3f} "
                      f"peak_dispatch_ms={dispatch:.3f} peak_publish_ms={publish:.3f} "
                      f"peak_owner_to_capture_ms={span:.3f}", flush=True)
                break


# EN: Time window dispatch during measured tab selections. Keep the CPU of
# the longest event batch separate from its elapsed time and other phases.
# RU: Замерить доставку событий окна при выборе вкладок. Разделить время ЦП
# самого длинного пакета, его полное время и остальные этапы.
def measure_window_input(warm, mode):
    pattern = (r"^FVM_PAIRED_WINDOW_INPUT start=[\d.]+ geometry=([\d.]+) window=([\d.]+) "
               r"stage=([\d.]+) events=([\d.]+) events_cpu=([-\d.]+) terminal=([\d.]+)$")
    samples = [tuple(map(float, row)) for row in re.findall(pattern, warm, re.MULTILINE)]
    if samples:
        geometry, window, stage, elapsed, cpu, terminal = max(samples, key=lambda row: row[3])
        print(f"{mode} window_samples={len(samples)} median_events_ms={median(row[3] for row in samples):.3f} "
              f"max_events_ms={elapsed:.3f} event_cpu_ms={cpu:.3f} geometry_ms={geometry:.3f} "
              f"window_ms={window:.3f} stage_ms={stage:.3f} terminal_ms={terminal:.3f}", flush=True)


# EN: Validate the worker handoff and aggregate warm clicks separately for each file.
# RU: Проверить передачу задания и собрать прогретые замеры отдельно по каждому файлу.
def measure_switches(report, mode, selections):
    # EN: Count dispatch samples between presentations, including idle turns.
    # RU: Учесть и свободные проходы между показами вкладок.
    warm = report.split("Project tab selection 2 ", 1)[1].split(f"Project tab selection {selections} ", 1)[0]
    for phase in ("ACCEPT", "CAPTURE"):
        line = rf"^FVM_PAIRED_GC_{phase} ms=([\d.]+) handled=([01]) busy=([01])$"
        all_turns = re.findall(line, report, re.MULTILINE)
        turns = re.findall(line, warm, re.MULTILINE)
        label = "gc" if phase == "ACCEPT" else "gc_capture"
        if all_turns:
            active = sum(handled == "1" or busy == "1" for _, handled, busy in turns)
            elapsed = sum(float(ms) for ms, _, _ in turns)
            print(f"{mode} warm_{label}_turns={len(turns)} active_{label}_turns={active} "
                  f"{phase.lower()}_ms={elapsed:.3f}", flush=True)
        else:
            print(f"{mode} warm_{label}_turns=unobserved", flush=True)
    samples = {"short": [], "long": []}
    peak = None
    for frame in report.split("FVM_PROJECT_PRESENT\n")[1:]:
        marker = re.search(r"^Project tab selection (\d+) ([\d.]+) ms with the same file rows$", frame, re.MULTILINE)
        if not marker or int(marker[1]) <= 2:
            continue
        capture = re.search(r"^FVM_PAIRED_TAB_CAPTURE ([\d.]+)$", frame, re.MULTILINE)
        timing = re.search(r"^FVM_PAIRED_TAB_PHASES submit=([\d.]+) worker=([\d.]+) ready=([\d.]+) sdl=([\d.]+)$",
                           frame, re.MULTILINE)
        if not capture or not timing:
            raise RuntimeError(f"{mode} tab {marker[1]} missing capture or worker timings")
        elapsed = float(marker[2])
        stages = (float(capture[1]), *map(float, timing.groups()))
        hits = int("FVM_PAIRED_TAB_BITMAP " in frame)
        # The pixel probe runs inside present. SDL duration overlaps it.
        outside = elapsed - sum(stages[:-1])
        samples["short" if int(marker[1]) % 2 else "long"].append((elapsed, outside, *stages, hits))
        if peak is None or elapsed > peak[0]:
            peak = (elapsed, int(marker[1]), outside, *stages, hits)
    report_slowest_switch(report, mode, peak)
    measure_owner(report, mode, selections, peak[1])
    measure_window_input(warm, mode)
    for label, rows in samples.items():
        total, outside, capture, submit, worker, ready, sdl, hits = zip(*rows)
        ordered = sorted(total)
        p95 = ordered[math.ceil(len(total) * .95) - 1]
        p99 = ordered[math.ceil(len(total) * .99) - 1]
        print(f"{mode} {label} n={len(rows)} hits={sum(hits)} median_ms={median(total):.3f} p95_ms={p95:.3f} p99_ms={p99:.3f} "
              f"outside_ms={median(outside):.3f} capture_ms={median(capture):.3f} submit_ms={median(submit):.3f} "
              f"worker_ms={median(worker):.3f} "
              f"ready_ms={median(ready):.3f} sdl_ms={median(sdl):.3f}", flush=True)


# EN: Require local selection to present just the editor over unchanged project rows.
# RU: Проверить локальный показ редактора поверх неизменных строк проекта.
def check_project_switch_frames(report, mode, warm, require_bitmap, require_gutter, measure=False, selections=34):
    observed = {}
    for frame in report.split("FVM_PROJECT_PRESENT\n")[1:]:
        marker = re.search(r"^Project tab selection (\d+) ([0-9]+\.[0-9]+) ms with the same file rows$",
                           frame, re.MULTILINE)
        if marker is None:
            continue
        direction, elapsed = marker.groups()
        lines = frame[marker.end():].splitlines()
        editor = [line for line in lines if line.startswith("FVM_PAIRED_TAB_EDITOR ")]
        if direction in observed or len(editor) != 1 or any(line.startswith("FVM_PAIRED_PHASES ") for line in lines):
            raise RuntimeError(f"{mode} project tab selection {direction} did not present an isolated editor\n{report}")
        key = editor[0].split()[-1]
        observed[direction] = (elapsed, "FVM_PAIRED_TAB_BITMAP " + key in lines,
                               "FVM_PAIRED_GUTTER_BITMAP " + key in lines)
    expected = [str(index) for index in range(1, selections + 1 if measure else 7 if warm else 3)]
    if list(observed) != expected:
        raise RuntimeError(f"{mode} did not record the project tab selection frames in order\n{report}")
    if require_bitmap and not any(observed[direction][1] for direction in expected[2:]):
        raise RuntimeError(f"{mode} warm project tabs never reused a complete bitmap\n{report}")
    if require_gutter and not any(observed[direction][2] for direction in expected[2:]):
        raise RuntimeError(f"{mode} warm project tabs never skipped capture of a clean gutter\n{report}")
    if measure:
        measure_switches(report, mode, selections)
        return
    for direction, (elapsed, reused, gutter) in observed.items():
        detail = "cached bitmap" if reused else "retained window"
        suffix = " and cached gutter" if gutter else ""
        print(f"{mode} project tab selection {direction} in {elapsed} ms using its {detail}{suffix}", flush=True)


# EN: Open, switch and close the editors through the installed SDL desktop.
# RU: Открыть, переключить и закрыть редакторы в установленной IDE SDL.
def replay(out, native_events, work, mode, timeout, project=False, tab_menu=False, warm_tabs=False, require_bitmap=False,
           require_gutter=False, measure=False, warm_pairs=16):
    work.mkdir()
    original = MIXED_KEYS.encode()
    document = "/Scene.svg"
    if project:
        document = "/Entry.as3"
        (work / "tools").mkdir()
        entry = ("package { import flash.display.Sprite; import tools.scale; public class Entry "
                 "extends Sprite { public function Entry() { super(); trace(scale(21)); } } }")
        if measure:
            entry += "".join(f"\n// editor source line {line:03d}" for line in range(1, 151))
        if tab_menu:
            entry = entry.replace("import tools.scale;", "import tools.scale; import tools.bump;")
            entry = entry.replace("scale(21)", "bump(scale(21))")
            bump = b"package tools { public function bump(x:Number):Number { return x + 1; } }"
            (work / "tools/bump.as3").write_bytes(bump)
        (work / "Entry.as3").write_text(entry, encoding="utf-8")
        sibling = work / "tools/scale.as3"
        source = b"package tools { public function scale(x:Number):Number { return x * 2; } }"
        sibling.write_bytes(source)
    else:
        (work / "Scene.svg").write_bytes(original)
    assets = out / "desktop-ide-as3"
    args = (out / "disvm-runtime/disvm", "--styx-local-pair", out / "flashvm/flashvm_styx_player",
            mode, "--window", "--", "--at", "/rpc", "--assets", assets,
            "--document", document, "--", "--native-spawn", "--jit" if measure else mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(native_events), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_IDE_CRASH_DIR=str(work / "reports"))
    selections = 2 + 2 * warm_pairs
    env.pop("FVM_REPLAY_PROJECT_SELECTIONS", None)
    env.pop("FVM_REPLAY_PROJECT_LONG_ENTRY", None)
    if measure:
        env["FVM_REPLAY_PROJECT_LONG_ENTRY"] = entry
        env["FVM_REPLAY_PROJECT_SELECTIONS"] = str(selections)
    if project:
        env["FVM_REPLAY_PROJECT_SOURCE_TABS"] = "1"
        if not tab_menu:
            env["FVM_REPLAY_PROJECT_SOURCE_TIMING"] = "1"
            env["FVM_PAIRED_FRAME_TIMING"] = "1"
            if warm_tabs or require_bitmap or require_gutter:
                env["FVM_REPLAY_PROJECT_SOURCE_WARM"] = "1"
    with subprocess.Popen(args, cwd=work, env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
        try:
            report, _ = process.communicate(timeout=timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{mode} source tabs timed out\n{report}") from None
    required = ("PASS switched between independent drafts", "PASS object tab returned",
                "PASS frame tab returned", "independent panes and acknowledged shutdown")
    if tab_menu:
        required = ("PASS left menu closed and reopened the current tab from disk",
                    "PASS cancel kept the selected tab, all peers and the dirty draft",
                    "PASS close others retired both peers after discard",
                    "PASS reopen followed closure order and restored the last file from disk", required[-1])
    elif project:
        required = ("PASS standalone SWF grouped its imported source",
                    "PASS AS3 tab switches kept the indexed project rows visible",
                    "PASS AS3 project shelf listed the two compiler-selected files",
                    "PASS AS3 opened a project search result with Down and Enter",
                    "PASS AS3 project edits opened the changed line",
                    "PASS AS3 discarded project draft disappeared and saved edit remained",
                    "PASS AS3 recent source menu reopened a closed tab with the exact disk text",
                    "PASS AS3 project edit reopened the saved file at its changed line",
                    "PASS AS3 recent source menu restored the previously viewed tab", required[-1])
    if process.returncode or any(marker not in report for marker in required):
        raise RuntimeError(report)
    if tab_menu:
        if (sibling.read_bytes() != source or (work / "tools/bump.as3").read_bytes() != bump
                or (work / "Entry.as3").read_bytes() != entry.encode()):
            raise RuntimeError(f"{mode}: the tab menu changed project files on disk")
        print(f"PASS {mode} left tab menu, cancellation, discard and last-closed order", flush=True)
    elif project:
        if (work / "Entry.as3").read_bytes() != entry.encode():
            raise RuntimeError(f"{mode}: first project source changed during tab selection")
        if sibling.read_bytes() != source + b"\n// edited":
            raise RuntimeError(f"{mode}: the saved file differs after discarding its later draft")
        check_project_switch_frames(report, mode, warm_tabs or require_bitmap or require_gutter,
                                    require_bitmap, require_gutter, measure, selections)
        print(f"PASS {mode} project files, search, closed tabs and saved edits after discard", flush=True)
    else:
        if (work / "Scene.svg").read_bytes() != original:
            raise RuntimeError("Source navigation wrote the scene SVG")
        print(f"PASS {mode} bound movie tabs followed both source targets", flush=True)


# EN: Check precise nested selection and source ownership with the installed modules.
# RU: Проверить точное вложенное выделение и принадлежность исходников в установленных модулях.
def model(out, build, work, timeout):
    runtime = out / "disvm-runtime/disvm"
    compiler = build / "disvm-runtime/own-limbo/limbo_dis"
    source = prepare_model(runtime, compiler, work, "", out / "desktop-ide-as3", "as3-source-navigation.b")
    for mode in ("--no-jit", "--jit"):
        subprocess.run((runtime, "--native-spawn", mode, source), cwd=work, check=True, timeout=timeout)


# EN: Exercise both VM modes with the installed desktop and the same scene.
# RU: Проверить оба режима ВМ с установленной IDE и одной сценой.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("out", type=Path)
    parser.add_argument("--native-events", type=Path, required=True)
    parser.add_argument("--menu-events", type=Path)
    parser.add_argument("--build", type=Path, required=True)
    parser.add_argument("--timeout", type=int, default=45)
    parser.add_argument("--require-tab-bitmaps", action="store_true", help="repeat tab switches and require a cache hit")
    parser.add_argument("--require-gutter-bitmaps", action="store_true", help="repeat tab switches and require a clean gutter hit")
    parser.add_argument("--measure-tabs", action="store_true",
                        help="time switches between 1 and 151 lines in three player modes with DisVM JIT")
    parser.add_argument("--warm-tab-pairs", type=int, metavar="N",
                        help="measure N round trips after two initial selections with --measure-tabs (default 16)")
    args = parser.parse_args()
    if args.warm_tab_pairs is not None and (not args.measure_tabs or args.warm_tab_pairs < 1):
        parser.error("--warm-tab-pairs requires --measure-tabs and a positive round-trip count")
    with TemporaryDirectory(prefix="movie-source-tabs-") as directory:
        out = args.out.resolve()
        if args.measure_tabs:
            for mode in ("--no-jit", "--legacy-jit", "--jit"):
                replay(out, args.native_events.resolve(), Path(directory) / mode[2:], mode, args.timeout,
                       project=True, require_bitmap=True, require_gutter=True, measure=True,
                       warm_pairs=args.warm_tab_pairs or 16)
            return
        model(out, args.build.resolve(), Path(directory) / "model", args.timeout)
        for mode in ("--no-jit", "--jit"):
            replay(out, args.native_events.resolve(), Path(directory) / mode[2:], mode, args.timeout)
            replay(out, args.native_events.resolve(), Path(directory) / (mode[2:] + "-project"), mode, args.timeout,
                   project=True, require_bitmap=args.require_tab_bitmaps, require_gutter=args.require_gutter_bitmaps)
            if args.menu_events:
                replay(out, args.menu_events.resolve(), Path(directory) / (mode[2:] + "-menu"),
                       mode, args.timeout, project=True, tab_menu=True)


if __name__ == "__main__":
    main()
