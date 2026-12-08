# Copyright (c) 2026 bhgv
"""Exercise AS2 debugger commands in the ordinary SDL player without StyxRPC.
Проверить команды отладки AS2 в обычном SDL-плеере без StyxRPC.
"""

import argparse
import os
from pathlib import Path
import struct
import subprocess
import sys
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lib/styxrpc/tests/flashvm"))
from movie_assets import movie as swf_movie, push


# EN: Build a matched two-line movie and SWD for a deterministic source step.
# RU: Собрать согласованные двухстрочный ролик и SWD для шага по исходнику.
def source_pair():
    identity = bytes(range(1, 17))
    first = push(1) + b"\x17"
    second = push("GUEST") + b"\x26\x07"
    image = swf_movie(first + second, width=100, height=60, debug_id=identity)
    offset = image.index(first + second)
    symbols = b"FWD\x08" + struct.pack("<I", 3) + identity
    symbols += struct.pack("<III", 0, 1, 0) + b"guest.as\0var n = 1;\ntrace('GUEST');\0"
    for line, at in ((1, offset), (2, offset + len(first))):
        symbols += struct.pack("<IIII", 1, 1, line, at)
    return image, symbols + struct.pack("<I", 0xFFFFFFFF)


# EN/RU: Stop token, source stepping and trace evidence / номер остановки, шаг и вывод.
CONTROLLER = """
var guest = HostInput.openMovieDebug("SWF_HEX", 24, "SWD_HEX", true);
var stage = 0;
var first = 0;
var passed = false;
// EN: Check operand preservation and side effects before exercising the debugger.
// RU: Проверить значения операндов и побочные эффекты до запуска отладочных команд.
function checkViewOperators() {
    var hits = 0;
    var skippedAnd = false && ++hits;
    var skippedOr = "left" || ++hits;
    var selected = false || true && ++hits;
    var object = [];
    var alias = object || ++hits;
    var missing = 0 / 0;
    return skippedAnd === false && skippedOr === "left" && selected === 1 &&
        alias === object && hits === 1 && "2" == 2 && "2" !== 2 && 2 != 3 &&
        "b" > "a" && 3 >= 3 && 2 < 3 && 2 <= 2 &&
        !(missing < 2 || missing <= 2 || missing > 2 || missing >= 2) &&
        ((1 << 4) | 3) == 19 && (19 & 3) == 3;
}
var operatorsPassed = checkViewOperators();
function probeMovieDebug() {
    var running = guest.tick();
    if (running) {
        if (!stage && guest.debugStop) {
            first = guest.debugStop;
            if (guest.debugLine == 1 && guest.debugUnit == 1) {
                if (guest.control(6, first)) {
                    stage = 1;
                }
            }
        } else {
            if (stage == 1 && guest.debugStop > first) {
                if (guest.debugLine == 2 && !guest.control(2, first)) {
                    if (guest.control(2, guest.debugStop)) {
                        stage = 2;
                    }
                }
            }
        }
        if (stage == 2 && guest.output && !passed && operatorsPassed) {
            if (guest.output.indexOf("GUEST") == 0) {
                passed = true;
                var closed = guest.close();
                loadMovieNum("local-debug-passed.swf", 0);
            }
        }
    }
}
var timer = setInterval(probeMovieDebug, 10);
this.stop();
"""


# EN: Compile and run an AVM1 controller until its success SWF is loaded.
# RU: Собрать контроллер AVM1 и выполнить его до загрузки SWF с признаком успеха.
def run_controller(args, root, env, source, name):
    script = root / (name + ".as")
    script.write_text(source, encoding="utf-8")
    movie = compile_movie(args, root, script)
    for mode in ("--no-jit", "--jit"):
        result = subprocess.run((args.player, mode, "--mute", "--frames", "180", "--loads", "2", movie),
                                check=True, timeout=15, env=env, capture_output=True, text=True)
        if "local-debug-passed.swf: SWF8" not in result.stdout + result.stderr:
            raise RuntimeError(f"{mode} did not complete {name}:\n{result.stdout}{result.stderr}")
        print(f"PASS {name} {mode}")


# EN: Compile one source file into a linked SWF using the project tools.
# RU: Собрать один исходник в SWF штатными инструментами проекта.
def compile_movie(args, root, script):
    fir = root / (script.stem + ".fir")
    obj = fir.with_suffix(".swo")
    movie = fir.with_suffix(".swf")
    for command in ((args.as2, script, fir), (args.fir / "fir1", "object", fir, obj),
                    (args.swl, "link", movie, obj, "--fps", "60")):
        subprocess.run(command, check=True, timeout=20)
    return movie


# EN: Generate a matched pair, compile the AS controller, and run it in both player modes.
# RU: Получить согласованную пару, собрать AS и запустить его в обоих режимах плеера.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--fixture", type=lambda path: Path(path).resolve())
    for name in ("player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    env = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}
    with TemporaryDirectory(prefix="local-movie-debugger-") as directory:
        root = Path(directory)
        image, symbols = source_pair()
        if args.fixture:
            pair = root / "debug.bin"
            subprocess.run((args.fixture, pair), check=True, timeout=10)
            data = pair.read_bytes()
            split = int.from_bytes(data[4:8], "little")
            image, symbols = data[:split], data[split:]
        # EN/RU: Only successful controllers load this movie / этот ролик грузится после проверки.
        (root / "local-debug-passed.swf").write_bytes(image)
        run_controller(args, root, env, CONTROLLER.replace("SWF_HEX", image.hex())
                       .replace("SWD_HEX", symbols.hex()), "local-movie-debugger")
        fixtures = Path(__file__).resolve().parent
        tasks = compile_movie(args, root, fixtures / "flash-debug-tasks.as")
        controller = (fixtures / "local-movie-debug-tasks.as").read_text(encoding="utf-8")
        data = tasks.read_bytes().hex()
        chunks = ", ".join(f'"{data[index:index + 192]}"' for index in range(0, len(data), 192))
        run_controller(args, root, env, controller.replace("TASK_MOVIE_HEX", chunks),
                       "independent-local-debugger-tasks")


if __name__ == "__main__":
    main()
