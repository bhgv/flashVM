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
def graph(rpc, stop, partial=False):
    response = rpc("watch 1 0")
    if not response.get("ok") or response["steps"] != stop["steps"] or response["partial"] != partial:
        raise RuntimeError(f"Incomplete or stale typed Watch: {response}")
    slots = {f"+{offset}": bytes.fromhex(name).decode()
             for offset, name in (slot.split(":") for slot in stop["symbols"].split()[4].split(","))}
    return decode_rows(response["graph"], slots)


# EN: Decode complete copied edges with optional source names for frame slots.
# RU: Декодировать полные скопированные связи с необязательными именами ячеек кадра.
def decode_rows(graph, slots):
    rows = {}
    for row in graph.split(";"):
        parent, obj, kind, label, value = row.split()
        name = bytes.fromhex(label).decode()
        if parent == "f0":
            name = slots.get(name, name)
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


# EN: Send a scalar edit using the exact stop key, named path and copied value.
# RU: Передать правку с точным номером остановки, именованным путём и скопированным значением.
def change(rpc, stop, path, previous, desired, error=None):
    key = "/".join(part.encode().hex() for part in path.split("/"))
    answer = rpc(f"watch-edit 1 0 {stop} {key} {previous.encode().hex()} {desired.encode().hex()}")
    if error is None:
        if not answer.get("ok"):
            raise RuntimeError(f"Watch edit refused for {path}: {answer}")
    elif answer.get("ok") or answer.get("error") != error:
        raise RuntimeError(f"Watch edit for {path} should report {error!r}: {answer}")


# EN: Compare and change multiple typed values, including an alias and a pick field.
# RU: Сверить и изменить типизированные числа, включая общую ссылку и поле варианта.
def edits(rpc, stop):
    steps = stop["steps"]
    change(rpc, steps - 1, "record/inner/count", "0x2a", "71", "stale or read-only stop")
    change(rpc, steps, "record/inner/count", "0x29", "71", "value changed")
    change(rpc, steps, "record/pair/t0", "0x3", "256", "value outside the declared type")
    change(rpc, steps, "refs/[1]/inner/count", "0x2a", "71", "field unavailable")
    change(rpc, steps, "selected/<tag>", "Data", "2", "field unavailable")
    change(rpc, steps, "refs/[0]/inner/count", "0x2a", "-0b1")
    change(rpc, steps, "selected/amount", "-2.25", "1.25e1")
    change(rpc, steps, "record/inner/count", "0x2a", "0x47")
    rows = graph(rpc, stop)
    record = rows["f0", "record"][0]
    shared = rows["f0", "alias"][0]
    selected = rows["f0", "selected"][0]
    signed_word = rows[rows[shared, "inner"][0], "count"][2]
    if (signed_word not in ("0xffffffff", "0xffffffffffffffff") or
            rows[rows[record, "inner"][0], "count"][2] != "0x47" or rows[selected, "amount"][2] != "12.5"):
        raise RuntimeError("The edited leaf or its alias was not refreshed")
    change(rpc, steps, "shared/inner/count", signed_word, "42")
    change(rpc, steps, "selected/amount", "12.5", "-2.25")


# EN: Run the VM with private debugger carriers and use only retained-frame commands.
# RU: Запустить VM с частными каналами отладчика и посылать команды для удержанных кадров.
def verify(runtime, work, mode, line, artifact="typed.dis", checks=None):
    commands, inputfd = socket.socketpair()
    output, outputfd = socket.socketpair()
    with commands, output, inputfd, outputfd, output.makefile("rb") as reader, subprocess.Popen(
        [runtime, "--debug-fds", str(inputfd.fileno()), str(outputfd.fileno()), "--debug-at-entry", mode, artifact],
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
            if checks is not None:
                checks(rpc, stop)
                print(f"PASS typed Dis Watch: paged scalars and records, list aliases, exact stops ({mode})", flush=True)
                return
            inspect(graph(rpc, stop), 42)
            edits(rpc, stop)
            inspect(graph(rpc, stop), 71)
            if not rpc(f"break 1 {stop['sourcepc']}").get("ok") or not rpc("continue 1").get("ok"):
                raise RuntimeError("Cannot continue to the next Watch sample")
            inspect(graph(rpc, frame(rpc, stop["steps"])), 72)
            print(f"PASS typed Dis Watch: records, arrays, aliases, pick and guarded scalar edits ({mode})", flush=True)
        finally:
            if target.poll() is None:
                target.kill()


# EN: Read one named array page for the supplied retained stop.
# RU: Прочитать страницу именованного массива для указанной удерживаемой остановки.
def page(rpc, stop, name, cursor):
    reply = rpc(f"watch-page 1 0 {stop} {cursor} {name.encode().hex()}")
    if not reply.get("ok") or reply["steps"] != stop or not reply["exact"]:
        raise RuntimeError(f"Cannot read {name}[{cursor}] at step {stop}: {reply}")
    return decode_rows(reply["graph"], {}), reply["next"]


# EN: Verify guarded pages and numeric writes beyond the initial snapshot.
# RU: Проверить защищённые страницы и правки чисел за пределами исходного снимка.
def paged_checks(rpc, stop):
    steps = stop["steps"]
    roots = graph(rpc, stop, partial=True)
    queue = roots["f0", "queue"][0]
    head = roots[queue, "head"][0]
    tail = roots[queue, "tail"][0]
    if roots[tail, "head"][0] != head or roots[head, "tag"] != ("-", "word", "0x33"):
        raise RuntimeError("List heads did not retain their shared record identity")
    numbers, cursor = page(rpc, steps, "samples", 32)
    if numbers["f0", "[36]"] != ("-", "word", hex(1036)) or cursor != 40:
        raise RuntimeError("Incorrect first uncopied scalar range")
    numbers, cursor = page(rpc, steps, "samples", cursor)
    if numbers["f0", "[44]"][2] != hex(1044) or cursor:
        raise RuntimeError("Incorrect last partial page")
    window, cursor = page(rpc, steps, "window", 32)
    if window["f0", "[32]"][2] != hex(1036) or cursor != 40:
        raise RuntimeError("A sliced array lost its view-relative indices")
    for frame_index, start, name in ((0, 41, "window"), (0, 0, "queue"), (7, 0, "samples")):
        rejected = rpc(f"watch-page 1 {frame_index} {steps} {start} {name.encode().hex()}")
        if rejected.get("ok"):
            raise RuntimeError(f"Unexpected Watch page for {name} at frame {frame_index}, index {start}")
    records, cursor = page(rpc, steps, "cells", 32)
    first = records["f0", "[32]"][0]
    cell = records["f0", "[37]"][0]
    linked = records[cell, "shared"][0]
    if (records[cell, "amount"][2] != hex(337) or cursor != 40 or records[first, "shared"][0] != linked or
            records[linked, "tag"][2] != "0x33"):
        raise RuntimeError("An uncopied record or its alias was lost")
    change(rpc, steps, "cells/[37]/amount", hex(337), "401")
    change(rpc, steps, "window/[32]", hex(1036), "1400")
    change(rpc, steps, "queue/tail/head/tag", "0x33", "52")
    if not rpc(f"break 1 {stop['sourcepc']}").get("ok") or not rpc("continue 1").get("ok"):
        raise RuntimeError("Cannot continue to the next page sample")
    fresh = frame(rpc, steps)
    stale = rpc(f"watch-page 1 0 {steps} 32 {b'samples'.hex()}")
    if stale.get("ok") or stale.get("error") != "stale stop":
        raise RuntimeError(f"Old Watch page was accepted: {stale}")
    numbers, _ = page(rpc, fresh["steps"], "samples", 32)
    records, _ = page(rpc, fresh["steps"], "cells", 32)
    cell = records["f0", "[37]"][0]
    linked = records[cell, "shared"][0]
    if (numbers["f0", "[36]"][2] != hex(1401) or records[cell, "amount"][2] != hex(402) or
            records[linked, "tag"][2] != "0x34"):
        raise RuntimeError("Edits or subsequent changes disappeared from a later page")


# EN: Compile an ordinary Dis image with a companion SBL and run both engines.
# RU: Собрать обычный образ Dis с соседним SBL и проверить оба движка.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("runtime", "limbo"):
        parser.add_argument("--" + name, type=lambda path: Path(path).resolve(), required=True)
    args = parser.parse_args()
    line = next(index for index, text in enumerate(SOURCE.read_text().splitlines(), 1) if "# watch stop" in text)
    paged = SOURCE.with_name("paged_watch_target.b")
    pageline = next(index for index, text in enumerate(paged.read_text().splitlines(), 1) if "# page stop" in text)
    with TemporaryDirectory(prefix="typed-dis-watch-") as directory:
        work = Path(directory)
        subprocess.run([args.limbo, "-g", "-I", ROOT / "disVM/upstream/module", "-o", work / "typed.dis", SOURCE],
                       check=True, timeout=15)
        subprocess.run([args.limbo, "-g", "-I", ROOT / "disVM/upstream/module", "-o", work / "paged.dis", paged],
                       check=True, timeout=15)
        for mode in ("--no-jit", "--jit"):
            verify(args.runtime / "disvm", work, mode, line)
            verify(args.runtime / "disvm", work, mode, pageline, "paged.dis", paged_checks)


if __name__ == "__main__":
    main()
