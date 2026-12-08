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
from movie_tree_fixture import tree_source_pair


# EN: Build a matched two-line movie and SWD. A repeated frame has its own file.
# RU: Собрать двухстрочный ролик и SWD. У повторного кадра отдельный файл.
def source_pair(repeated=False):
    identity = bytes(range(1, 17))
    first = push(1) + b"\x17"
    second = push("GUEST") + (b"\x26" if repeated else b"\x26\x07")
    frame = first + second
    frames = (frame, frame) if repeated else (frame,)
    image = swf_movie(*frames, width=100, height=60, debug_id=identity)
    symbols = b"FWD\x08" + struct.pack("<I", 3) + identity
    offset = 0
    for unit, name in enumerate((b"guest.as", b"second.as") if repeated else (b"guest.as",), 1):
        offset = image.index(frame, offset)
        symbols += struct.pack("<III", 0, unit, 0) + name + b"\0var n = 1;\ntrace('GUEST');\0"
        for line, at in ((1, offset), (2, offset + len(first))):
            symbols += struct.pack("<IIII", 1, unit, line, at)
        offset += len(frame)
    return image, symbols + struct.pack("<I", 0xFFFFFFFF)


# EN: Put a large own Array into the frame before the second source stop.
# RU: Поместить большой собственный Array в кадр перед второй остановкой.
def watch_source_pair():
    identity = bytes(range(33, 49))
    first = push("samples", *range(1063, 999, -1), 64) + b"\x42\x3c"
    second = push("GUEST") + b"\x26\x07"
    image = swf_movie(first + second, width=100, height=60, debug_id=identity)
    offset = image.index(first)
    symbols = b"FWD\x08" + struct.pack("<I", 3) + identity
    symbols += struct.pack("<III", 0, 1, 0) + b"page.as\0var samples = [];\ntrace('GUEST');\0"
    symbols += struct.pack("<IIIIIIII", 1, 1, 1, offset, 1, 1, 2, offset + len(first))
    return image, symbols + struct.pack("<I", 0xFFFFFFFF)


# EN: Wrap a linked movie with a fixed test DebugID and return canonical SWF bytes.
# RU: Добавить тестовый DebugID и получить канонические байты связанного SWF.
def debug_image(movie, identity):
    content = movie.read_bytes()
    if content.startswith(b"CWS"):
        content = b"FWS" + content[3:8] + zlib.decompress(content[8:])
    tags = 12 + (5 + 4 * (content[8] >> 3) + 7) // 8
    content = content[:tags] + tag(63, identity) + content[tags:]
    return content[:4] + struct.pack("<I", len(content)) + content[8:]


# EN: Map real compiler output at two loop action boundaries and the local declaration.
# RU: Сопоставить результат компилятора с двумя границами действий цикла и объявлением.
def task_source_pair(movie, source, duplicate=False):
    identity = bytes(range(17, 33))
    content = debug_image(movie, identity)
    symbols = b"FWD\x08" + struct.pack("<I", 3) + identity
    declarations = []
    code = push("workerLabel") + b"\x96"
    at = content.index(code)
    while at >= 0:
        declarations.append(at)
        at = content.find(code, at + len(code))
    if len(declarations) != (2 if duplicate else 1):
        raise RuntimeError("Unexpected compiled worker declarations")
    sections = []
    for unit, declaration in enumerate(declarations, 1):
        name = b"tasks.as" if unit == 1 else b"other.as"
        text = source.read_bytes()
        if duplicate:
            text = b"\n" * 5 + b"var workerLabel = label;\nvar count = 0;\nwhile (true) {\ncount = count + 1;\n}\n"
        loop = content.index(b"\x96\x02\x00\x05\x01", declaration)
        increment = content.index(push("count") + b"\x1c", loop)
        returned = content.index(push("workerLabel") + b"\x1c", increment)
        end = content.index(b"\x3e", returned) + 1
        sections.append(content[declaration:end])
        symbols += struct.pack("<III", 0, unit, 0) + name + b"\0" + text + b"\0"
        for line, at in ((6, declaration), (8, loop), (9, increment)):
            symbols += struct.pack("<IIII", 1, unit, line, at)
    if duplicate and sections[0] != sections[1]:
        raise RuntimeError("Compiler produced distinguishable AVM1 bodies")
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
        image, symbols = watch_source_pair()
        controller = (fixtures / "local-movie-watch-page.as").read_text(encoding="utf-8")
        run_controller(args, root, env, controller.replace("SWF_HEX", hex_chunks(image))
                       .replace("SWD_HEX", hex_chunks(symbols)), "local-watch-own-fields")
        image, symbols = tree_source_pair()
        packed = b"CWS" + image[3:8] + zlib.compress(image[8:])
        tree = (fixtures / "local-movie-debug-tree.as").read_text(encoding="utf-8")
        run_controller(args, root, env, tree.replace("SWF_HEX", hex_chunks(packed))
                       .replace("SWD_HEX", hex_chunks(symbols)), "live-movieclip-tree")
        image, symbols = source_pair(repeated=True)
        controller = (fixtures / "local-movie-debug-frame-source.as").read_text(encoding="utf-8")
        run_controller(args, root, env, controller.replace("SWF_HEX", hex_chunks(image))
                       .replace("SWD_HEX", hex_chunks(symbols)), "distinct-frame-source")
        tasks = compile_movie(args, root, fixtures / "flash-debug-tasks.as")
        controller = (fixtures / "local-movie-debug-tasks.as").read_text(encoding="utf-8")
        run_controller(args, root, env, controller.replace("TASK_MOVIE_HEX", hex_chunks(tasks.read_bytes())),
                       "independent-local-debugger-tasks")
        mapped = (fixtures / "local-movie-debug-task-source.as").read_text(encoding="utf-8")
        for duplicate in (False, True):
            path = fixtures / ("flash-debug-duplicate-tasks.as" if duplicate else "flash-debug-tasks.as")
            guest = compile_movie(args, root, path) if duplicate else tasks
            movie, swd = task_source_pair(guest, path, duplicate)
            packed = b"CWS" + movie[3:8] + zlib.compress(movie[8:])
            controller = (mapped.replace("TASK_MOVIE_HEX", hex_chunks(packed))
                          .replace("TASK_SWD_HEX", hex_chunks(swd))
                          .replace("TASK_UNIT", "2" if duplicate else "1"))
            name = "distinct-worker-source" if duplicate else "local-worker-source-debugger"
            run_controller(args, root, env, controller, name)


if __name__ == "__main__":
    main()
