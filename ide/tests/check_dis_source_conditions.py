# Copyright (c) 2026 bhgv
"""Check Dis source catalogs and conditional breakpoints at real VM entry.
Проверить каталог Dis и условия на точках при реальном входе в VM.
"""

import argparse
from contextlib import ExitStack
from pathlib import Path
from shutil import copy2
import subprocess
import sys
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "lib/styxrpc/tests/flashvm"))
from run import stream_pair

ENTRY = '''implement Entry;
include "sys.m";
Entry: module { init: fn(); };
State: adt { amount: int; label: string; };
Child: module { tick: fn(count: int, values: array of int, scale: real, state: ref State): int; };
init()
{
    sys := load Sys Sys->PATH;
    child := load Child "child.dis";
    values := array[2] of int;
    values[1] = 42;
    state := ref State(7, "alpha");
    total := 0;
    for (count := 0; count <= 12; ++count) {
        if (count == 0) {
            total += child->tick(count, nil, -1.5, state);
        } else {
            total += child->tick(count, values, -1.5, state);
        }
        sys->sleep(3);
    }
    if (total < 0) { raise "fail: negative result"; }
    sys->sleep(4000);
}
'''

CHILD = '''implement Child;
State: adt { amount: int; label: string; };
Child: module { tick: fn(count: int, values: array of int, scale: real, state: ref State): int; };
tick(count: int, values: array of int, scale: real, state: ref State): int
{
    return count * 3 + 1;
}
'''

SCRIPT = '''include "sys.m";
sys: Sys = load Sys Sys->PATH;
run(sys: Sys)
{
    for (index := 0;; ++index) {
        sys->sleep(12);
    }
}
run(sys);
'''

DRIVER = '''implement Driver;
include "sys.m";
include "scriptcmd.m";
Driver: module { init: fn(); };
init()
{
    sys := load Sys Sys->PATH;
    script := load Scriptcmd "./entry.bs";
    if (script == nil) {
        raise "fail: " + sys->sprint("%r");
    }
    script->__limbo_script_entry("./entry.bs" :: nil);
}
'''


# EN: Start a real target and mounted observer with separate command, reply and notice carriers.
# RU: Запустить цели и наблюдателя с отдельными каналами команд, ответов и уведомлений.
def verify(args, work, mode, image, marker):
    with ExitStack() as stack:
        pairs = [stream_pair() for _ in range(4)]
        for pair in pairs:
            for stream in pair:
                stack.enter_context(stream)
        (command_in, command_out), (reply_in, reply_out), (events_in, events_out), (client, server) = pairs

        # EN: Keep the inherited carrier alive until the exact child has retired.
        # RU: Сохранять переданное соединение до завершения конкретного процесса.
        def launch(argv, *streams):
            process = stack.enter_context(subprocess.Popen(
                argv, cwd=work, pass_fds=tuple(stream.fileno() for stream in streams)))
            stack.callback(lambda: process.kill() if process.poll() is None else None)
            return process

        runtime = args.runtime / "disvm"
        launch([runtime, "--debug-fds", str(command_in.fileno()), str(reply_out.fileno()),
                "--debug-events", str(events_out.fileno()), "--debug-at-entry", mode, image],
               command_in, reply_out, events_out)
        launch([args.player, "--fd", str(server.fileno()), mode], server)
        for stream in (command_in, reply_out, events_out, server):
            stream.close()
        result = subprocess.run(
            [runtime, "--styx-mount-fd", str(client.fileno()), "--at", "/presentation",
             "--fd", "8", str(command_out.fileno()), "--fd-wait", "9", str(reply_in.fileno()),
             "--fd-wait", "10", str(events_in.fileno()), "--", mode, "check.dis"],
            cwd=work, pass_fds=(client.fileno(), command_out.fileno(), reply_in.fileno(), events_in.fileno()),
            capture_output=True, text=True, timeout=20,
        )
        if result.returncode or marker not in result.stdout:
            raise RuntimeError(result.stdout + result.stderr)
        print(f"{marker} ({mode})", flush=True)


# EN: Compile the observer once and exercise loaded, deferred and embedded map routes.
# RU: Собрать наблюдатель один раз и проверить загруженные, отложенные и встроенные карты.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "limbo", "player"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    with TemporaryDirectory(prefix="dis-source-conditions-") as directory:
        root = Path(directory)
        includes = ["-I", ROOT / "disVM/upstream/module", "-I", ROOT / "disVM/module",
                    "-I", ROOT / "ide/dis/bridge"]
        subprocess.run([args.limbo, *includes, "-o", root / "check.dis",
                        ROOT / "ide/dis/tests/dis_source_conditions.b"], check=True, timeout=15)
        for mode, name, script in (("--no-jit", "interpreted", False), ("--jit", "jit", False),
                                   ("--no-jit", "script", True)):
            work = root / name
            work.mkdir()
            copy2(root / "check.dis", work / "check.dis")
            copy2(args.runtime / "idedebug.dis", work / "idedebug.dis")
            if script:
                (work / "entry.bs").write_text(SCRIPT)
                path = work / "driver.b"
                path.write_text(DRIVER)
                subprocess.run([args.limbo, *includes, "-g", "-o", work / "driver.dis", path],
                               check=True, timeout=15)
                verify(args, work, mode, "driver.dis", "PASS Dis embedded script catalog and condition")
            else:
                for stem, source in (("entry", ENTRY), ("child", CHILD)):
                    path = work / (stem + ".b")
                    path.write_text(source)
                    subprocess.run([args.limbo, *includes, "-g", "-o", work / (stem + ".dis"), path],
                                   check=True, timeout=15)
                (work / ".flashvm-dis-modules").write_text("child.dis\t/child.sbl\n")
                verify(args, work, mode, "entry.dis",
                       "PASS Dis deferred conditions, ADT fields, return values and UTF-8 Watch editing")


if __name__ == "__main__":
    main()
