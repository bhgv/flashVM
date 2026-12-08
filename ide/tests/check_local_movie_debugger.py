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
import zlib
from tempfile import TemporaryDirectory

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "lib/styxrpc/tests/flashvm"))
from movie_assets import movie as swf_movie, push, tag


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


# EN: Map real compiler output at two loop action boundaries and the local declaration.
# RU: Сопоставить результат компилятора с двумя границами действий цикла и объявлением.
def task_source_pair(movie, source):
    content = movie.read_bytes()
    if content.startswith(b"CWS"):
        content = b"FWS" + content[3:8] + zlib.decompress(content[8:])
    identity = bytes(range(17, 33))
    tags = 12 + (5 + 4 * (content[8] >> 3) + 7) // 8
    content = content[:tags] + tag(63, identity) + content[tags:]
    content = content[:4] + struct.pack("<I", len(content)) + content[8:]
    declaration = content.index(push("workerLabel"))
    loop = content.index(b"\x96\x02\x00\x05\x01", declaration)
    increment = content.index(push("count") + b"\x1c", loop)
    symbols = b"FWD\x08" + struct.pack("<I", 3) + identity
    symbols += struct.pack("<III", 0, 1, 0) + b"tasks.as\0" + source.read_bytes() + b"\0"
    for line, at in ((6, declaration), (8, loop), (9, increment)):
        symbols += struct.pack("<IIII", 1, 1, line, at)
    return content, symbols + struct.pack("<I", 0xFFFFFFFF)


# EN: Supply a bounded number of short AVM1 string literals for linked bytecode.
# RU: Передать байткод набором коротких строковых литералов AVM1.
def hex_chunks(data):
    text = data.hex()
    return ", ".join(f'"{text[index:index + 192]}"' for index in range(0, len(text), 192))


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
        run_controller(args, root, env, controller.replace("TASK_MOVIE_HEX", hex_chunks(tasks.read_bytes())),
                       "independent-local-debugger-tasks")
        movie, swd = task_source_pair(tasks, fixtures / "flash-debug-tasks.as")
        mapped = (fixtures / "local-movie-debug-task-source.as").read_text(encoding="utf-8")
        run_controller(args, root, env, mapped.replace("TASK_MOVIE_HEX", hex_chunks(b"CWS" + movie[3:8] + zlib.compress(movie[8:])))
                       .replace("TASK_SWD_HEX", hex_chunks(swd)), "local-worker-source-debugger")


if __name__ == "__main__":
    main()
