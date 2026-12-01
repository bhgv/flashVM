# Copyright (c) 2026 bhgv
# EN: Verify live function timings through the real native supervisor.
# RU: Проверить живые замеры функций через штатный нативный супервизор.
from pathlib import Path
import os
import select
import subprocess
import sys
import tempfile

from debugger.client import PipeDebugger
from test_owner_location import compile_image
from test_retained_debug import require, retained

SOURCE = """implement ProfileProbe;
include "sys.m";
ProfileProbe: module { init: fn(); tick: fn(value: int): int; };

tick(value: int): int
{
    if (value >= 64) {
        raise "profile probe exceeded its expected input";
    }
    return value + 1;
}

init()
{
    sys := load Sys Sys->PATH;
    probe := load ProfileProbe "probe.dis";
    if (probe == nil) {
        raise "profile fixture module unavailable";
    }
    value := 0;
    for (index := 0; index < 64; ++index) {
        value = probe->tick(value);
    }
    sys->print("PROFILE ready %d\\n", value);
    bytes := array[1] of byte;
    if (sys->read(sys->fildes(0), bytes, 1) != 1 || bytes[0] != byte 'x') {
        raise "profile fixture did not receive its release";
    }
}
"""  # Guest returns its profiled calls before blocking in a supervised native read.


# EN: Read copied rows while the guest is running and retained, then release it
# through ordinary input. The supervisor owns only its delegated command pipes.
# RU: Читать строки на ходу и при удержании гостя, затем отпустить его обычным
# вводом. Супервизор владеет только переданными ему каналами команд.
def check(runtime, image, mode, enabled):
    env = {**os.environ, "VM_FUNCTION_PROFILE": str(int(enabled))}
    session = PipeDebugger(runtime, [mode, image], env=env, cwd=image.parent, stdin=subprocess.PIPE,
                           stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    child = session.process
    try:
        require(select.select([child.stdout], [], [], 5)[0], "no profile fixture readiness")
        require(child.stdout.readline() == "PROFILE ready 64\n", "profile fixture did not complete its calls")
        pid = session.command("list 0")["pid"]
        require(pid > 0, "missing profile fixture resident")
        running = session.command("profile 0")
        require(running.get("ok") and running["profile.enabled"] == int(enabled), "wrong live profiler state")
        for field in ("process.threads", "process.rss_bytes", "process.busy_tid", "process.busy_cpu_percent"):
            require(field in running, "missing runtime field " + field)
        require(running["process.busy_cpu_percent"] == "unavailable", "first sample fabricated CPU history")
        if enabled:
            rows = [value.split() for key, value in running.items() if key.startswith("profile.row.")]
            require(1 <= len(rows) <= 6 and running["profile.sites"] >= len(rows), "wrong ranked snapshot size")
            totals = [int(row[4]) for row in rows]
            require(totals == sorted(totals, reverse=True), "profile rows were not ordered by inclusive time")
            tick = next((row for row in rows if row[1] == "tick"), None)
            require(tick is not None and tick[3] == "64" and 0 < int(tick[5]) <= int(tick[4]),
                    "missing completed tick intervals: " + repr(rows))
        else:
            require(running["profile.sites"] == 0 and "profile.row.0" not in running, "disabled profile has rows")
        require(not session.command("profile " + str(pid)).get("ok"), "profile accepted a resident operand")
        require(not session.command("profile 0 extra").get("ok"), "profile accepted a trailing argument")
        cookie = session.session
        session.session = "0" * 32
        require(session.command("profile 0").get("error") == "stale session", "profile accepted a stale session")
        session.session = cookie
        require(session.command("pause " + str(pid)).get("accepted"), "profile fixture pause refused")
        before = retained(session, pid)
        stopped = session.command("profile 0")
        require(stopped.get("ok") and stopped.get("profile.row.0") == running.get("profile.row.0"),
                "read drained or changed the completed profile")
        after = session.command("status " + str(pid))
        require(after.get("retained") and after["steps"] == before["steps"], "profile moved the retained guest")
        require(session.command("continue " + str(pid)).get("accepted"), "profile fixture resume refused")
        out, error = child.communicate("x", timeout=10)
        require(child.returncode == 0 and "PASS Dis application completed" in out + error, out + error)
        print(f"PASS DisVM live profile {mode}, enabled={int(enabled)}, running and retained", flush=True)
    finally:
        session.close()
        if child.poll() is None:
            child.kill()
            child.wait()


# EN: Compile a source-matched fixture and exercise both execution engines.
# RU: Собрать согласованный образ и проверить оба режима исполнения.
def main():
    runtime, compiler, include = (Path(value).resolve() for value in sys.argv[1:4])
    root = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="live-dis-profile-") as directory:
        source = Path(directory) / "probe.b"
        image = source.with_suffix(".dis")
        source.write_text(SOURCE, encoding="utf-8")
        compile_image(compiler, include, root, source, image)
        check(runtime, image, "--no-jit", False)
        for mode in ("--no-jit", "--jit"):
            check(runtime, image, mode, True)


if __name__ == "__main__":
    main()
