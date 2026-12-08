# Copyright (c) 2026 bhgv
"""Exercise AS2 debugger commands in the ordinary SDL player without StyxRPC.
Проверить команды отладки AS2 в обычном SDL-плеере без StyxRPC.
"""

import argparse
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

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


# EN: Generate a matched pair, compile the AS controller, and run it in both player modes.
# RU: Получить согласованную пару, собрать AS и запустить его в обоих режимах плеера.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("fixture", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    env = {**os.environ, "SDL_VIDEODRIVER": "dummy", "SDL_AUDIODRIVER": "dummy"}
    with TemporaryDirectory(prefix="local-movie-debugger-") as directory:
        root = Path(directory)
        pair = root / "debug.bin"
        subprocess.run((args.fixture, pair), check=True, timeout=10)
        data = pair.read_bytes()
        split = int.from_bytes(data[4:8], "little")
        script = root / "controller.as"
        script.write_text(CONTROLLER.replace("SWF_HEX", data[:split].hex())
                          .replace("SWD_HEX", data[split:].hex()), encoding="utf-8")
        fir = root / "controller.fir"
        obj = root / "controller.swo"
        movie = root / "controller.swf"
        for command in ((args.as2, script, fir), (args.fir / "fir1", "object", fir, obj),
                        (args.swl, "link", movie, obj, "--fps", "60")):
            subprocess.run(command, check=True, timeout=20)
        # EN/RU: A second valid SWF is requested only after the debug checks.
        # После успешной отладки контроллер запрашивает второй корректный SWF.
        (root / "local-debug-passed.swf").write_bytes(data[:split])
        for mode in ("--no-jit", "--jit"):
            result = subprocess.run((args.player, mode, "--mute", "--frames", "120", "--loads", "2", movie),
                                    check=True, timeout=15, env=env, capture_output=True, text=True)
            if "local-debug-passed.swf: SWF8" not in result.stdout + result.stderr:
                raise RuntimeError(f"{mode} did not complete AS2 operator or local debugger checks:\n{result.stdout}{result.stderr}")
            print(f"PASS local movie debugging and AS2 View operators {mode}")


if __name__ == "__main__":
    main()
