#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Check local SharedObject lifetimes and SOL bytes across desktop runs.
RU: Проверка времени жизни SharedObject, данных SOL и независимости запусков VM.
"""
import os
from pathlib import Path
import struct
import sys
import tempfile

from async_loading import get, when
from child_loading import method_call, push, require, swf
from data_object_loading import make, play
from movie_loader_class import fail, invoke, store

# Flash Player 8.0.22 on-disk fixture. FP7 produces the same reference indices.
ADOBE_GRAPH = bytes.fromhex(
    "00bf000000935443534f0004000000000013464c415348564d5f414d46305f4f5241434c4500000000"
    "000278310f000000093c656e747279202f3e00000264310b40fe24000000000000000000026f3103"
    "000473656c66070002000009000002613108000000020001310700020000090000027832070001"
    "00000264320b40fe24000000000000000000026f32070002000002613207000300"
)
AMBIGUOUS_GRAPH = bytes.fromhex(
    "00bf000000395443534f0004000000000012464c415348564d5f414d46305f414d42494700000000"
    "0001610300000900000162030000090000016307000100"
)


def local(name, scope="/"):
    """EN: Look up a shared object from the calling SWF. RU: Получить объект из вызывающего SWF."""
    arguments = [push(name)]
    if scope is not None:
        arguments.append(push(scope))
    return invoke("SharedObject", "getLocal", *arguments)


def require_same(left, right):
    """EN: Require identical object references. RU: Проверить идентичность ссылок."""
    return when(left + right + b"\x66\x12", fail("shared reference did not survive"))


def write_value(path, value):
    """EN: Assign one managed data property. RU: Присвоить одно свойство данных."""
    return store(path, push(value))


def create_record():
    """EN: Fill a record with scalars, sparse arrays, XML, Date and a cyclic Object.
    RU: Заполнить запись скалярами, разреженным массивом, XML, Date и циклическим объектом.
    """
    actions = store("_root.so", local("RoundTrip")) + require_same(get("_root.so"), local("RoundTrip"))
    actions += store("_root.size", invoke("_root.so", "getSize")) + require("_root.size", 0)
    actions += write_value("_root.so.data.text", "café") + write_value("_root.so.data.score", 42)
    actions += make("_root.so.data.array", "Array", 5)
    actions += get("_root.so.data.array") + push(4, "tail") + b"\x4f"
    actions += get("_root.so.data.array") + push("label", "sparse") + b"\x4f"
    actions += make("_root.so.data.xml", "XML", "<entry>value</entry>")
    actions += make("_root.so.data.date", "Date", 123456)
    actions += store("_root.so.data.literal", push("label", "from literal", 1) + b"\x43")
    actions += make("_root.so.data.graph", "Object")
    actions += store("_root.so.data.graph.self", get("_root.so.data.graph"))
    actions += store("_root.so.data.alias", get("_root.so.data.graph"))
    actions += when(invoke("_root.so", "flush", push(64)) + b"\x12", fail("local flush failed"))
    # The second value is written implicitly when the owning player closes.
    actions += write_value("_root.so.data.closed", "saved at close")
    return actions


def inspect_record():
    """EN: Check restored values, Array holes and AMF0 references.
    RU: Проверить восстановленные значения, пропуски в Array и ссылки AMF0.
    """
    actions = store("_root.so", local("RoundTrip"))
    actions += require("_root.so.data.text", "café") + require("_root.so.data.score", 42)
    actions += require("_root.so.data.closed", "saved at close")
    actions += require("_root.so.data.literal.label", "from literal")
    actions += require("_root.so.data.array.length", 5) + require("_root.so.data.array.4", "tail")
    actions += require("_root.so.data.array.label", "sparse")
    actions += when(invoke("_root.so.data.array", "hasOwnProperty", push("0")), fail("Array holes became entries"))
    actions += store("_root.xml", invoke("_root.so.data.xml", "toString"))
    actions += require("_root.xml", "<entry>value</entry>")
    actions += store("_root.time", invoke("_root.so.data.date", "getTime")) + require("_root.time", 123456)
    actions += require_same(get("_root.so.data.graph"), get("_root.so.data.graph.self"))
    actions += require_same(get("_root.so.data.alias"), get("_root.so.data.graph"))
    return actions


def clear_record():
    """EN: Clear one live record and verify that it has no encoded fields.
    RU: Очистить запись и проверить отсутствие закодированных полей.
    """
    actions = store("_root.so", local("RoundTrip"))
    actions += method_call("_root.so", "clear")
    actions += store("_root.size", invoke("_root.so", "getSize")) + require("_root.size", 0)
    return actions


def record_bytes(path):
    """EN: Validate the file envelope independently of the VM's parser.
    RU: Проверить заголовок файла независимо от разбора VM.
    """
    data = path.read_bytes()
    if len(data) < 20 or data[:2] != b"\x00\xbf" or data[6:16] != b"TCSO\x00\x04\x00\x00\x00\x00":
        raise AssertionError(data[:24])
    if struct.unpack_from(">I", data, 2)[0] != len(data) - 6:
        raise AssertionError("incorrect SOL length")
    return data


def strict_record():
    """EN: Use a native AMF0 strict Array input with a separate envelope.
    RU: Собрать отдельную запись AMF0 с плотным Array.
    """
    name = b"RoundTrip"
    payload = b"TCSO\x00\x04\x00\x00\x00\x00" + struct.pack(">H", len(name)) + name + b"\x00" * 4
    payload += b"\x00\x05dense\x0a\x00\x00\x00\x02\x00" + struct.pack(">d", 3)
    payload += b"\x02\x00\x04text\x00"
    return b"\x00\xbf" + struct.pack(">I", len(payload)) + payload


def adobe_profile(player, mode, film, profile):
    """EN: Prove source-format selection, identity and profile isolation.
    RU: Проверить выбор исходного формата, идентичность и разделение профилей.
    """
    film.write_bytes(swf([create_record() + b"\x07"]))
    play(player, mode, film)
    legacy = {path: path.read_bytes() for path in profile.rglob("*.sol")}
    legacy_record = next(path for path, data in legacy.items() if b"saved at close" in data)

    os.environ["FLASHVM_SHARED_OBJECTS_FORMAT"] = "adobe"
    try:
        actions = create_record()
        actions += store("_root.so.data.xmlAlias", get("_root.so.data.xml"))
        actions += store("_root.so.data.root", get("_root.so.data"))
        film.write_bytes(swf([actions + b"\x07"]))
        play(player, mode, film)
        new_records = set(profile.rglob("*.sol")) - legacy.keys()
        if len(new_records) != 1 or not all(path.read_bytes() == data for path, data in legacy.items()):
            raise AssertionError("Adobe profile overwrote a FlashVM record")
        record = new_records.pop()
        if not record.name.startswith("shared-adobe-"):
            raise AssertionError(record)
        emitted = record_bytes(record)
        if b"\x00\x04root\x0d\x00" not in emitted:
            raise AssertionError("Adobe root field did not use the unsupported-value marker")

        actions = inspect_record()
        actions += require_same(get("_root.so.data.xmlAlias"), get("_root.so.data.xml"))
        actions += require_same(get("_root.so.data.root"), b"\x96\x01\x00\x03")
        film.write_bytes(swf([actions + b"\x07"]))
        play(player, mode, film)

        record.write_bytes(ADOBE_GRAPH)
        actions = store("_root.so", local("RoundTrip"))
        for first, second in (("x1", "x2"), ("o1", "o1.self"), ("o1", "o2"), ("o1", "a1.1"), ("a1", "a2")):
            actions += require_same(get("_root.so.data." + first), get("_root.so.data." + second))
        actions += when(get("_root.so.data.d1") + get("_root.so.data.d2") + b"\x66", fail("Date became an alias"))
        actions += store("_root.time", invoke("_root.so.data.d2", "getTime")) + require("_root.time", 123456)
        film.write_bytes(swf([actions + b"\x07"]))
        play(player, mode, film)
        if record.read_bytes() != ADOBE_GRAPH:
            raise AssertionError("opening the Adobe record rewrote its bytes")

        record.write_bytes(AMBIGUOUS_GRAPH)
        actions = store("_root.so", local("RoundTrip"))
        actions += require_same(get("_root.so.data.c"), get("_root.so.data.a"))
        film.write_bytes(swf([actions + b"\x07"]))
        play(player, mode, film)
    finally:
        os.environ["FLASHVM_SHARED_OBJECTS_FORMAT"] = "flashvm"

    legacy_record.write_bytes(AMBIGUOUS_GRAPH)
    actions = store("_root.so", local("RoundTrip"))
    actions += require_same(get("_root.so.data.c"), get("_root.so.data.b"))
    film.write_bytes(swf([actions + b"\x07"]))
    play(player, mode, film)
    if record.read_bytes() != AMBIGUOUS_GRAPH or legacy_record.read_bytes() != AMBIGUOUS_GRAPH:
        raise AssertionError("opening an ambiguous record changed its provenance")


def main():
    """EN: Start independent player contexts sharing only the configured disk profile.
    RU: Запустить независимые контексты плеера с общим каталогом данных.
    """
    player, mode = sys.argv[1:]
    player = str(Path(player).resolve())
    with tempfile.TemporaryDirectory() as folder:
        root = Path(folder)
        profile = root / "profile"
        profile.mkdir()
        os.environ["FLASHVM_SHARED_OBJECTS_DIR"] = str(profile)
        os.environ.pop("FLASHVM_SHARED_OBJECTS_FORMAT", None)
        film = root / "movie.swf"
        for action in (create_record, inspect_record, clear_record):
            film.write_bytes(swf([action() + b"\x07"]))
            play(player, mode, film)
            records = list(profile.rglob("*.sol"))
            if action is clear_record:
                if records:
                    raise AssertionError("clear retained a file")
            elif len(records) != 1 or b"saved at close" not in record_bytes(records[0]):
                raise AssertionError(records)
            if action is inspect_record:
                encoded = records[0]
                dense = strict_record()
                encoded.write_bytes(dense)
                check = store("_root.so", local("RoundTrip"))
                check += require("_root.so.data.dense.length", 2) + require("_root.so.data.dense.0", 3)
                check += require("_root.so.data.dense.1", "text")
                film.write_bytes(swf([check + b"\x07"]))
                play(player, mode, film)
                if encoded.read_bytes() != dense:
                    raise AssertionError("an unchanged imported record was rewritten")

                malformed = dense[:-1]
                encoded.write_bytes(malformed)
                null_value = b"\x96\x01\x00\x02"  # ActionPush with the null type.
                check = require_same(local("RoundTrip"), null_value)
                film.write_bytes(swf([check + b"\x07"]))
                play(player, mode, film)
                if encoded.read_bytes() != malformed:
                    raise AssertionError("a failed read damaged the backing file")
                encoded.write_bytes(dense)

        # LocalPath omitted uses the movie path. An identically named record in another SWF is distinct.
        first = store("_root.so", local("Private", None)) + write_value("_root.so.data.secret", "first")
        film.write_bytes(swf([first + b"\x07"]))
        play(player, mode, film)
        second = store("_root.so", local("Private", None))
        second += store("_root.size", invoke("_root.so", "getSize")) + require("_root.size", 0)
        (root / "second.swf").write_bytes(swf([second + b"\x07"]))
        play(player, mode, root / "second.swf")
        adobe_profile(player, mode, film, profile)


if __name__ == "__main__":
    main()
