# Copyright (c) 2026 bhgv
"""Verify editing, Test Movie and debugging of MovieClip scripts in the installed desktop.
Проверить редактирование, Test Movie и отладку скриптов MovieClip в установленной IDE.
"""

import argparse
import os
from pathlib import Path
import signal
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree

from check_as3_desktop_camera import MIXED_KEYS, ONION_SCENE


# EN: Place a scripted child inside the red clip at the normal editor target.
# Two separate brush outlines provide an independent paint layer to compare on save.
# RU: Поместить дочерний клип с кодом внутрь красного клипа в обычной точке редактора.
# Два контура кисти дают независимый слой для сравнения после сохранения.
def nested_scene(two_instances=False):
    old = 'trace("NESTED OLD");'.encode().hex()
    parent = (
        "T|4|ChildClip|4|ChildClip|120|120\n"
        f"J|1|{old}\nL|ChildArt|1\nK|1\n"
        "P|child-art|0|14697540|0|1|~|M 0 0 L 120 0 L 120 120 L 0 120 Z \nE|4\n"
        "T|3|ParentClip|3|ParentClip|120|120\nL|ParentArt|1\nK|1\n"
        "P|child|4|0|0|1|~|M 0 0 L 120 0 L 120 120 L 0 120 Z \nE|3\n"
    )
    paint = (
        "L|Brushes|1\nK|1\n"
        "P|brush-a|0|2382532|0|1|~|M 440 361 L 580 361 C 590 361 590 381 580 381 L 440 381 C 430 381 430 361 440 361 Z \n"
        "P|brush-b|0|2267477|0|1|~|M 610 401 L 742 401 C 752 401 752 421 742 421 L 610 421 C 600 421 600 401 610 401 Z \n"
    )
    rows = "L|Actor|1\nK|1|2\n"
    if two_instances:
        rows += "P|left|3|0|0|1|~|M 40 160 L 145 160 L 145 280 L 40 280 Z \n"
    return (ONION_SCENE.replace("L|Backdrop|1", parent + "L|Backdrop|1")
            .replace("L|Actor|1\nK|1\nP|before|0|14697540", rows + "P|before|3|0")
            .replace("L|Guide|0", paint + "L|Guide|0"))


# EN: Require an actual stop, step, breakpoint and trace from the installed UI.
# RU: Проверить остановку, шаг, точку останова и вывод в установленной IDE.
def replay(args, work, language, mode, saved=None):
    work.mkdir()
    fixture = ONION_SCENE
    if args.nested:
        fixture = nested_scene(args.nested_reopen) if saved is None else saved.decode()
    if args.timeline:
        # A later AS3 callback must have its own source unit. / Следующий скрипт AS3 получает отдельную единицу.
        later = 'trace("Later frame");'.encode().hex()
        fixture = MIXED_KEYS.replace("N|3|Arrival", f"J|4|{later}\nN|3|Arrival")
    (work / "Scene.svg").write_bytes(fixture.encode())
    env = dict(os.environ, LD_PRELOAD=str(args.native_events),
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_IDE_CRASH_DIR=str(work / "reports"))
    env.pop("FVM_REPLAY_MOVIE_AS1", None)
    env.pop("FVM_REPLAY_NESTED_CODE", None)
    if args.nested:
        env["FVM_REPLAY_NESTED_CODE"] = "reopen" if saved is not None else "pair" if args.nested_reopen else "1"
    if args.timeline:
        env["FVM_REPLAY_TIMELINE_CODE"] = "1"
    if language == "AS1":
        env["FVM_REPLAY_MOVIE_AS1"] = "1"
    command = (args.disvm, "--styx-local-pair", args.player, mode, "--window", "--", "--at", "/rpc",
               "--assets", args.assets, "--document", "/Scene.svg", "--",
               "--native-spawn", mode, args.assets / "desktop-paired.dis")
    with subprocess.Popen(command, cwd=work, env=env, stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT, start_new_session=True, text=True) as process:
        try:
            report, _ = process.communicate(timeout=args.timeout)
        except subprocess.TimeoutExpired:
            os.killpg(process.pid, signal.SIGKILL)
            report, _ = process.communicate()
            raise RuntimeError(f"{language} {mode} did not finish\n{report}") from None
    if saved is not None:
        markers = ("PASS Debug reopened the right nested source at its exact first line",
                   "PASS Debug stepped in the restored nested source",
                   "PASS returned to the right placement without changing the saved SVG",
                   "independent panes and acknowledged shutdown")
        if process.returncode or any(marker not in report for marker in markers):
            raise RuntimeError(report)
        if (work / "Scene.svg").read_bytes() != saved or list(work.glob("*.as3")):
            raise RuntimeError(f"{mode} debugging the reloaded SVG changed its source storage")
        print(report, end="", flush=True)
        return
    if args.nested:
        first = 'trace("NESTED NEW");'
        code = first + '\ntrace("NESTED DEBUG END");\ntrace("SAVED WITH SVG");'
        old_row = 'J|1|' + 'trace("NESTED OLD");'.encode().hex()
        new_row = 'J|1|' + code.encode().hex()
        markers = ("opened existing nested source in", "Test Movie presented the first nested scene frame in",
                   "Test Movie produced updated child output in", "Debug stopped in nested source in",
                   "Debug stepped to the next nested source line of the edited draft", "saved only the nested source",
                   "independent panes and acknowledged shutdown")
        if process.returncode or any(marker not in report for marker in markers):
            raise RuntimeError(report)
        source = ElementTree.fromstring(fixture).find("{*}metadata").text.splitlines()
        actual = ElementTree.parse(work / "Scene.svg").find("{*}metadata").text.splitlines()
        if actual != [new_row if row == old_row else row for row in source] or list(work.glob("*.as3")):
            raise RuntimeError(f"{mode} changed the nested placement, brush shapes or source storage")
        print(report, end="", flush=True)
        return (work / "Scene.svg").read_bytes()
    expected = ("opened at the first authored line", "stepped to the second authored line",
                "honored the source editor breakpoint", "produced the exact guest trace")
    markers = tuple(f"PASS bound Debug {step}" for step in expected)
    if (process.returncode or "independent panes and acknowledged shutdown" not in report or
            any(marker not in report for marker in markers)):
        raise RuntimeError(report)
    if args.timeline:
        rows = (work / "Scene.svg").read_text(encoding="utf-8").splitlines()
        declaration = "var value = 40;" if language == "AS1" else "var value:Number = 40;"
        script = "\n".join((declaration, "value = value + 2;", "trace(value);", "value = value + 1;"))
        row = ("I" if language == "AS1" else "J") + f"|2|{script.encode().hex()}"
        if row not in rows or "S|3|73746f7028293b" not in rows or f"J|4|{later}" not in rows:
            raise RuntimeError("The scene did not preserve the three frame scripts")
        if language == "AS3" and "PASS AS3 executed a separate script on the later frame" not in report:
            raise RuntimeError(report)
    print(report, end="", flush=True)


# EN: Replay both attached languages in the interpreter and JIT.
# RU: Проверить оба языка привязанных скриптов в интерпретаторе и JIT.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "assets", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--timeout", type=int, default=45)
    target = parser.add_mutually_exclusive_group()
    target.add_argument("--timeline", action="store_true", help="edit a root frame through the Frame menu")
    target.add_argument("--nested", action="store_true", help="run and debug an edited nested AS3 MovieClip")
    target.add_argument("--nested-reopen", action="store_true", help="save and reopen two nested clip placements")
    args = parser.parse_args()
    args.nested = args.nested or args.nested_reopen
    with TemporaryDirectory(prefix="paired-bound-debug-") as directory:
        root = Path(directory)
        for language in (("AS3",) if args.nested else ("AS1", "AS3")):
            for mode in ("--no-jit", "--jit"):
                print(f"{language} {mode} bound Debug", flush=True)
                name = f"{language}-{mode[2:]}"
                saved = replay(args, root / name, language, mode)
                if args.nested_reopen:
                    replay(args, root / (name + "-reopen"), language, mode, saved=saved)


if __name__ == "__main__":
    main()
