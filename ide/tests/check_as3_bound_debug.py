# Copyright (c) 2026 bhgv
"""Verify AS1 and AS3 MovieClip debugging in the installed desktop.
Проверить отладку MovieClip на AS1 и AS3 в установленной IDE.
"""

import argparse
import os
from pathlib import Path
import signal
import subprocess
from tempfile import TemporaryDirectory

from check_as3_desktop_camera import MIXED_KEYS, ONION_SCENE


# EN: Require an actual stop, step, breakpoint and trace from the installed UI.
# RU: Проверить остановку, шаг, точку останова и вывод в установленной IDE.
def replay(args, work, language, mode):
    work.mkdir()
    fixture = ONION_SCENE
    if args.timeline:
        # A later AS3 callback must have its own source unit. / Следующий скрипт AS3 получает отдельную единицу.
        later = 'trace("Later frame");'.encode().hex()
        fixture = MIXED_KEYS.replace("N|3|Arrival", f"J|4|{later}\nN|3|Arrival")
    (work / "Scene.svg").write_bytes(fixture.encode())
    env = dict(os.environ, LD_PRELOAD=str(args.native_events),
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy",
               FVM_IDE_CRASH_DIR=str(work / "reports"))
    env.pop("FVM_REPLAY_MOVIE_AS1", None)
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
    parser.add_argument("--timeline", action="store_true", help="edit a root frame through the Frame menu")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-bound-debug-") as directory:
        root = Path(directory)
        for language in ("AS1", "AS3"):
            for mode in ("--no-jit", "--jit"):
                print(f"{language} {mode} bound Debug", flush=True)
                replay(args, root / f"{language}-{mode[2:]}", language, mode)


if __name__ == "__main__":
    main()
