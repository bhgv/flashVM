# Copyright (c) 2026 bhgv
"""Check typed Watch rows from a real DisVM at two retained stops.
Проверить строки типизированного Watch из DisVM на двух остановках.
"""

import argparse
import json
from pathlib import Path
import socket
import subprocess
from tempfile import TemporaryDirectory
from time import monotonic, sleep

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "ide/dis/tests/typed_watch_target.b"


# EN: Read the exact stopped frame within a bounded time after resuming its owner.
# RU: Получить остановленный кадр за ограниченное время после запуска владельца.
def frame(rpc, after=-1):
    deadline = monotonic() + 5
    while monotonic() < deadline:
        response = rpc("backtrace 1 0")
        if response.get("ok") and response["steps"] > after:
            return response
        sleep(0.002)
    raise RuntimeError(f"No new retained frame after {after}: {response}")


# EN: Decode the frozen graph by parent and source member name, preserving object identities.
# RU: Прочитать граф по родителю и имени поля, сохранив идентификаторы объектов.
def graph(rpc, stop):
    response = rpc("watch 1 0")
    if not response.get("ok") or response["steps"] != stop["steps"] or response["partial"]:
        raise RuntimeError(f"Incomplete or stale typed Watch: {response}")
    slots = {f"+{offset}": bytes.fromhex(name).decode()
             for offset, name in (slot.split(":") for slot in stop["symbols"].split()[4].split(","))}
    rows = {}
    for row in response["graph"].split(";"):
        parent, obj, kind, label, value = row.split()
        name = bytes.fromhex(label).decode()
        if parent == "f0":
            name = slots[name]
        rows[parent, name] = obj, kind, "" if value == "-" else bytes.fromhex(value).decode()
    return rows


# EN: Require typed leaves, active variant selection and stable alias identities.
# RU: Проверить типы полей, выбор активного варианта и совпадение общих ссылок.
def inspect(rows, count):
    record = rows["f0", "record"][0]
    inner = rows[record, "inner"][0]
    pair = rows[record, "pair"][0]
    shared = rows["f0", "shared"][0]
    alias = rows["f0", "alias"][0]
    refs = rows["f0", "refs"][0]
    values = rows["f0", "values"][0]
    saved = rows[values, "[0]"][0]
    saved_inner = rows[saved, "inner"][0]
    selected = rows["f0", "selected"][0]
    expected = [
        (rows[inner, "count"], ("-", "word", hex(count))),
        (rows[inner, "weight"], ("-", "number", "-1.5")),
        (rows[pair, "t0"], ("-", "byte", "0x3")),
        (rows[pair, "t1"], ("-", "big", "-0x2a")),
        (rows[record, "label"][1:], ("string", "watch")),
        (rows[refs, "[0]"][0], shared),
        (alias, shared),
        (rows[refs, "[1]"], ("-", "nil", "")),
        (rows[saved_inner, "count"], ("-", "word", "0x2a")),
        (rows[selected, "<tag>"], ("-", "tag", "Data")),
        (rows[selected, "code"], ("-", "word", "0x7")),
        (rows[selected, "amount"], ("-", "number", "-2.25")),
        ((selected, "note") in rows, False),
    ]
    for actual, wanted in expected:
        if actual != wanted:
            raise RuntimeError(f"Typed Watch mismatch: {actual!r} != {wanted!r}")


# EN: Run the VM with private debugger carriers and use only retained-frame commands.
# RU: Запустить VM с частными каналами отладчика и посылать команды для удержанных кадров.
def verify(runtime, work, mode, line):
    commands, inputfd = socket.socketpair()
    output, outputfd = socket.socketpair()
    with commands, output, inputfd, outputfd, output.makefile("rb") as reader, subprocess.Popen(
        [runtime, "--debug-fds", str(inputfd.fileno()), str(outputfd.fileno()), "--debug-at-entry", mode, "typed.dis"],
        pass_fds=(inputfd.fileno(), outputfd.fileno()), cwd=work,
    ) as target:
        inputfd.close()
        outputfd.close()
        output.settimeout(5)
        token = ""

        # EN: Exchange one bounded debugger request using the current session token.
        # RU: Обменяться одним ограниченным запросом с токеном текущего сеанса.
        def rpc(command):
            commands.sendall((token + command + "\n").encode())
            return json.loads(reader.readline(4096))

        try:
            token = "@" + rpc("hello 0")["session"] + " "
            stop = frame(rpc)
            for _ in range(stop["instructions"]):
                if int(stop["symbols"].split()[0]) == line:
                    break
                if not rpc("step 1").get("ok"):
                    raise RuntimeError(f"Cannot step to the Watch fixture boundary: {stop}")
                stop = frame(rpc, stop["steps"])
            else:
                raise RuntimeError("Watch fixture did not reach its source line")
            inspect(graph(rpc, stop), 42)
            if not rpc(f"break 1 {stop['sourcepc']}").get("ok") or not rpc("continue 1").get("ok"):
                raise RuntimeError("Cannot continue to the next Watch sample")
            inspect(graph(rpc, frame(rpc, stop["steps"])), 43)
            print(f"PASS typed Dis Watch: inline records, tuples, arrays, aliases, pick ({mode})", flush=True)
        finally:
            if target.poll() is None:
                target.kill()


# EN: Compile an ordinary Dis image with a companion SBL and run both engines.
# RU: Собрать обычный образ Dis с соседним SBL и проверить оба движка.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    line = next(index for index, text in enumerate(SOURCE.read_text().splitlines(), 1) if "# watch stop" in text)
    with TemporaryDirectory(prefix="typed-dis-watch-") as directory:
        work = Path(directory)
        subprocess.run([args.limbo, "-g", "-I", ROOT / "disVM/upstream/module", "-o", work / "typed.dis", SOURCE],
                       check=True, timeout=15)
        for mode in ("--no-jit", "--jit"):
            verify(args.runtime / "disvm", work, mode, line)


if __name__ == "__main__":
    main()
