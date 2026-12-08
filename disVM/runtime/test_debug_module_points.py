# Copyright (c) 2026 bhgv
"""Check exact deferred Dis breakpoints. / Проверить отложенные точки модулей Dis."""

from pathlib import Path
import select
import subprocess
import sys
import tempfile
import time

from debugger.client import PipeDebugger
from test_owner_location import compile_image
from test_retained_debug import require, retained


MODULE = """implement Worker;
Worker: module { work: fn(value: int): int; };
work(value: int): int
{
    return value * 3 + 1;
}
"""  # Source compiled into two independently loaded modules.


# EN: Run the real supervisor and check stops in two modules with identical code.
# RU: Проверить через штатный супервизор остановки в двух модулях с одинаковым кодом.
def check(runtime, main, modules, work, mode):
    arguments = [mode, "--native-spawn", str(main)]
    session = PipeDebugger(runtime, arguments, cwd=work,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    process = session.process
    try:
        require(select.select([process.stdout], [], [], 5)[0], "no Dis startup")
        ready = process.stdout.readline()
        require(ready.startswith("READY "), ready)
        pid = int(ready.split()[1])
        require(session.command(f"status {pid}")["path"] == str(main), "startup left root module")
        coordinates = [f"{pid} 0 {str(path).encode().hex()}" for path in modules]
        require(not session.command(f"break {pid} 0 00").get("ok"), "accepted NUL module path")
        for coordinate in coordinates:
            require(session.command("break " + coordinate).get("ok"), "deferred point not accepted")
        for expected, coordinate in zip(modules, coordinates):
            stop = retained(session, pid)
            require(stop["path"] == str(expected) and stop["pc"] == 0,
                    f"wrong module or PC in stop {stop}")
            require(session.command("clear " + coordinate).get("ok"), "exact clear was rejected")
            require(session.command(f"continue {pid}").get("ok"), "resume was rejected")
            # Leave this freeze before expecting the other module's pause.
            deadline = time.monotonic() + 2
            while process.poll() is None and time.monotonic() < deadline:
                sample = session.command(f"status {pid}")
                if not sample.get("retained") or sample.get("steps") != stop["steps"]:
                    break
        output, error = process.communicate(timeout=5)
        require(process.returncode == 0 and "DONE 23" in output, output + error)
    finally:
        session.close()
        if process.poll() is None:
            process.kill()
            process.wait()


# EN: Compile a root and two live modules, then exercise both dispatch engines.
# RU: Собрать основной и два вызываемых модуля, затем проверить оба движка.
def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="dis-module-points-") as directory:
        work = Path(directory)
        deep = work / ("module-path-" * 8)
        deep.mkdir()
        source = work / "worker.b"
        source.write_text(MODULE, encoding="utf-8")
        modules = (deep / "first.dis", deep / "second.dis")
        for module in modules:
            compile_image(compiler, include, root, source, module)
        script = work / "main.b"
        script.write_text(f"""implement Main;
include "sys.m";
include "processctl.m";
Main: module {{init: fn(); }};
Worker: module {{work: fn(value: int): int;}};
init()
{{
    sys := load Sys Sys->PATH;
    control := load Processctl Processctl->PATH;
    sys->print("READY %d\\n", control->pid());
    sys->sleep(750);
    a := load Worker "{modules[0]}";
    b := load Worker "{modules[1]}";
    sys->print("DONE %d\\n", a->work(3) + b->work(4));
}}
""", encoding="utf-8")
        entry = work / "main.dis"
        compile_image(compiler, include, root, script, entry)
        for mode in ("--no-jit", "--jit"):
            check(runtime, entry, modules, work, mode)
            print(f"PASS exact breakpoints in two Dis modules {mode}")


if __name__ == "__main__":
    main()
