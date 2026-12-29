# Copyright (c) 2026 bhgv
"""Replay source tabs in the installed AS3 desktop in both execution modes.
Проверить вкладки исходников в установленной IDE AS3 в обоих режимах.
"""
import argparse
import os
from pathlib import Path
import re
import signal
import subprocess
from tempfile import TemporaryDirectory

from check_as3_desktop_camera import MIXED_KEYS
from check_as3_library import prepare_model


# EN: Require local selection to present just the editor over unchanged project rows.
# RU: Проверить локальный показ редактора поверх неизменных строк проекта.
def check_project_switch_frames(report, mode, warm, require_bitmap, require_gutter):
    observed = {}
    for frame in report.split("FVM_PROJECT_PRESENT\n")[1:]:
        marker = re.search(r"^Project tab selection ([1-6]) ([0-9]+\.[0-9]+) ms with the same file rows$",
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
    expected = [str(index) for index in range(1, 7 if warm else 3)]
    if list(observed) != expected:
        raise RuntimeError(f"{mode} did not record the project tab selection frames in order\n{report}")
    if require_bitmap and not any(observed[direction][1] for direction in expected[2:]):
        raise RuntimeError(f"{mode} warm project tabs never reused a complete bitmap\n{report}")
    if require_gutter and not any(observed[direction][2] for direction in expected[2:]):
        raise RuntimeError(f"{mode} warm project tabs never skipped capture of a clean gutter\n{report}")
    for direction, (elapsed, reused, gutter) in observed.items():
        detail = "cached bitmap" if reused else "retained window"
        suffix = " and cached gutter" if gutter else ""
        print(f"{mode} project tab selection {direction} in {elapsed} ms using its {detail}{suffix}", flush=True)


# EN: Open, switch and close the editors through the installed SDL desktop.
# RU: Открыть, переключить и закрыть редакторы в установленной IDE SDL.
def replay(out, native_events, work, mode, timeout, project=False, tab_menu=False, warm_tabs=False, require_bitmap=False,
           require_gutter=False):
    work.mkdir()
    original = MIXED_KEYS.encode()
    document = "/Scene.svg"
    if project:
        document = "/Entry.as3"
        (work / "tools").mkdir()
        entry = ("package { import flash.display.Sprite; import tools.scale; public class Entry "
                 "extends Sprite { public function Entry() { super(); trace(scale(21)); } } }")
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
            "--document", document, "--", "--native-spawn", mode, assets / "desktop-paired.dis")
    env = dict(os.environ, LD_PRELOAD=str(native_events), SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_IDE_CRASH_DIR=str(work / "reports"))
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
        if sibling.read_bytes() != source + b"\n// edited":
            raise RuntimeError(f"{mode}: the saved file differs after discarding its later draft")
        check_project_switch_frames(report, mode, warm_tabs or require_bitmap or require_gutter, require_bitmap, require_gutter)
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
    args = parser.parse_args()
    with TemporaryDirectory(prefix="movie-source-tabs-") as directory:
        out = args.out.resolve()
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
