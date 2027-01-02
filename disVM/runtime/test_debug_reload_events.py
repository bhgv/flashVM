# Copyright (c) 2027 bhgv
# EN: Verify a real supervisor replacement and its retained native entry without polling.
# RU: Проверить настоящую замену супервизора и удерживаемый нативный вход без опроса.
import os
from pathlib import Path
import select
import socket
import subprocess
import sys
import tempfile
import time

from debugger.client import PipeDebugger

PROGRAM = '''implement ReloadEvent;
include "sys.m";
ReloadEvent: module {init: fn();};
init()
{
    sys := load Sys Sys->PATH;
    sys->print("%s\\n");
}
'''


# EN: Fail on an unmet protocol invariant. / RU: Отказ при нарушении инварианта протокола.
def require(condition, message):
    if not condition:
        raise RuntimeError(message)


# EN: Calculate the supervisor's FNV-1a fingerprint of admitted bytes.
# RU: Вычислить FNV-1a для принимаемых супервизором байтов.
def fingerprint(data):
    result = 2166136261
    for byte in data:
        result = ((result ^ byte) * 16777619) & 0xFFFFFFFF
    return result


# EN: Wait for acknowledgement of the first retained entry using actual socket readiness.
# RU: Дождаться подтверждённого входа по реальной готовности сокета.
def initial_stop(session, events):
    deadline = time.monotonic() + 10
    while True:
        pid = session.command("list 0").get("pid")
        if pid:
            state = session.command(f"status {pid}")
            if state.get("retained") and state.get("state") == "paused":
                return pid, state["steps"]
        remaining = deadline - time.monotonic()
        require(remaining > 0 and select.select([events], [], [], remaining)[0],
                "initial debugger event missing")
        require(events.recv(256), "event stream closed before entry")


# EN: Stage the compiled replacement in memory, then require a fresh stopped root
# and retirement of the old one immediately after the supervisor acknowledges it.
# RU: Передать новый образ в памяти, сразу после подтверждения проверить
# остановленный новый корень и завершение старого.
def check(runtime, work, mode, original, image, symbols):
    events, peer = socket.socketpair()
    with events, peer:
        session = PipeDebugger(runtime, ["--debug-events", str(peer.fileno()),
                                         "--debug-at-entry", "--native-spawn", mode, original.name],
                               pass_fds=(peer.fileno(),), cwd=work, stdout=subprocess.PIPE,
                               stderr=subprocess.PIPE, text=True,
                               env=dict(os.environ, DVM_DEBUG_RELOAD_IMAGE=str(work / "authorized.dis")))
        peer.close()
        try:
            old, stop = initial_stop(session, events)
            require(session.command(f"reload-begin {len(image)} {len(symbols)}").get("ok"), "stage refused")
            for part, data in enumerate((image, symbols)):
                for offset in range(0, len(data), 512):
                    chunk = data[offset:offset + 512].hex()
                    require(session.command(f"reload-bytes {part} {offset} {chunk}").get("ok"),
                            "fragment refused")
            result = session.command(f"reload-memory {old} {stop} {fingerprint(image)}", timeout=10)
            require(result.get("reloaded") and result["pid"] != old, f"reload refused: {result}")
            fresh = result["pid"]
            state = session.command(f"status {fresh}")
            require(state.get("retained") and state.get("state") == "paused", f"entry not retained: {state}")
            require(session.command(f"status {old}").get("error") == "gone", "old root remains")
            require(not (work / "authorized.dis").exists(), "unexpected replacement file")
            require(session.command(f"continue {fresh}").get("ok"), "resume refused")
            output, error = session.process.communicate(timeout=10)
            require(session.process.returncode == 0 and "NEW-ROOT" in output and "OLD-ROOT" not in output,
                    f"replacement was not executed: {output} {error}")
            print(f"PASS {mode}: retained native reload entry and retired previous root", flush=True)
        finally:
            session.close()
            if session.process.poll() is None:
                session.process.kill()
                session.process.wait()


# EN: Build both images from test source, then run interpreter and JIT cases.
# RU: Собрать оба образа из исходников теста и проверить интерпретатор/JIT.
def main():
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:4])
    with tempfile.TemporaryDirectory(prefix="disvm-debug-reload-") as directory:
        work = Path(directory)
        for name, marker in (("original", "OLD-ROOT"), ("replacement", "NEW-ROOT")):
            source = work / (name + ".b")
            source.write_text(PROGRAM % marker, encoding="utf-8")
            subprocess.run([compiler, "-g", "-I", include, "-o", work / (name + ".dis"), source],
                           check=True, timeout=30)
        image = (work / "replacement.dis").read_bytes()
        symbols = (work / "replacement.sbl").read_bytes()
        for mode in ("--no-jit", "--jit"):
            check(runtime, work, mode, work / "original.dis", image, symbols)


if __name__ == "__main__":
    main()
