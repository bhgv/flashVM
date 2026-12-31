# Copyright (c) 2026 bhgv
"""Verify first output and repeated Debug entry in the installed AS3 desktop.
Проверить первый вывод и повторную остановку Debug в установленной IDE на AS3.
"""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

PROGRAMS = {
    "as1": "var value = 40;\nvalue = value + 2;\ntrace(value);\n",
    "as2": "var value:Number = 40;\nvalue = value + 2;\ntrace(value);\n",
    "as3": """package {
    import flash.display.Sprite;
    public class Preview extends Sprite {
        public function Preview() {
            super();
            var brush:* = this.graphics;
            brush.beginFill(0x24b892);
            brush.drawRect(16, 16, 150, 100);
            brush.endFill();
            trace("movie launch fixture");
        }
    }
}
""",
}  # EN/RU: Exact guest output for all three language profiles / точный вывод трёх профилей.


# EN: Start one installed desktop with an unchanged multi-fragment source and
# verify both launches. The child uses the ordinary private socketpair.
# RU: Запустить установленную IDE с неизменным исходником из нескольких частей
# и проверить оба запуска через штатную пару сокетов.
def replay(args, work, language, mode, debug):
    work.mkdir()
    name = f"Preview.{language}"
    padding = "".join(f"// Keep the compiled snapshot intact across repeated launches. Source row {row:03}\n"
                      for row in range(43))
    original = (PROGRAMS[language] + padding).encode("utf-8")
    (work / name).write_bytes(original)
    environment = dict(os.environ, LD_PRELOAD=str(args.native_events),
                       SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    environment.pop("FVM_REPLAY_MOVIE_DEBUG", None)
    environment.pop("FVM_REPLAY_MOVIE_AVM1", None)
    environment.pop("FVM_REPLAY_MOVIE_EDITOR_BAR", None)
    editor_bar = getattr(args, "editor_debug_bar", False)
    if debug and editor_bar:
        environment["FVM_REPLAY_MOVIE_EDITOR_BAR"] = "1"
    if debug:
        environment["FVM_REPLAY_MOVIE_DEBUG"] = "1"
    if language in ("as1", "as2"):
        environment["FVM_REPLAY_MOVIE_AVM1"] = "1"
    entry = args.assets / "desktop-paired.dis"
    command = (args.disvm, "--styx-local-pair", args.player, mode, "--window", "--", "--at", "/rpc",
               "--assets", args.assets, "--document", "/" + name, "--", "--native-spawn", mode, entry)
    try:
        result = subprocess.run(command, cwd=work, env=environment, timeout=args.timeout,
                                capture_output=True, text=True)
    except subprocess.TimeoutExpired as error:
        output = (error.stdout or b"") + (error.stderr or b"")
        raise RuntimeError(f"{name} {mode} did not finish\n{output.decode(errors='replace')}") from error
    expected = ("stopped at entry", "confirmed a breakpoint in the ordinary editor",
                "reached a new stop after Step") if debug else ("presented guest output",)
    markers = tuple(f"PASS launch {attempt} {event}" for attempt in (1, 2) for event in expected)
    if debug and editor_bar:
        markers += ("PASS ordinary editor Debug, Into and Stop controlled two guest launches",)
    if (result.returncode or "independent panes and acknowledged shutdown" not in result.stdout or
            any(marker not in result.stdout for marker in markers)):
        raise RuntimeError(result.stdout + result.stderr)
    if (work / name).read_bytes() != original or list(work.glob("*.swf")):
        raise RuntimeError("Movie launch changed the workspace")
    print(result.stdout, end="", flush=True)


# EN: Exercise three guest languages in both execution modes through Test and Debug.
# RU: Проверить три языка в обоих режимах исполнения через Test и Debug.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "assets", "native-events"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    parser.add_argument("--timeout", type=int, default=45)
    parser.add_argument("--editor-debug-bar", action="store_true",
                        help="exercise the ordinary editor footer for both repeated Debug launches")
    parser.add_argument("--language", choices=tuple(PROGRAMS), action="append",
                        help="restrict the replay to selected languages")
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-movie-launch-") as temporary:
        root = Path(temporary)
        for language in args.language or PROGRAMS:
            for mode in ("--no-jit", "--jit"):
                for debug in (True,) if args.editor_debug_bar else (False, True):
                    intent = "debug" if debug else "test"
                    print(f"{language} {mode} {intent}", flush=True)
                    replay(args, root / f"{language}-{mode[2:]}-{intent}", language, mode, debug)


if __name__ == "__main__":
    main()
