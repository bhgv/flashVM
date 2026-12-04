#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""EN: Build and verify Flash 7/8 AVM1 probes.
RU: Собрать и сверить пробы AVM1 для Flash 7/8.
"""

import argparse
from functools import partial
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import os
from pathlib import Path
import struct
import subprocess
import tempfile
import threading
from urllib.parse import parse_qs

PROBE_VERSION = "$version"  # Identifies the projector in a posted trace.
SCALAR = "\U00010002"  # One scalar written as four bytes of UTF-8.
PAIR = "\ud800\udc02"  # The same number written as two three-byte surrogate units.
BMP = "\uff61"  # A UTF-16 unit ordered between the high surrogate and replacement marker.
VERSION_MIN = 7  # First SWF version with case-sensitive ordinary property names.
VERSION_MAX = 8  # Last SWF version included in these projector measurements.
REFERENCE = """scalarLength=1
scalarFirst=65533
pairLength=2
pairFirst=55296
pairSecond=56322
poolFirst=65533
bmpBeforeScalar=true
pairBeforeBmp=true
mixedX=0
mixedRotation=0
mixedRoot=undefined
mixedParent=undefined
mixedWidth=0
mixedTarget=/clip
mixedName=clip
mixedXPath=0
canonicalX=12
mixedXAfterWrite=12
canonicalXAfterPathWrite=18
plainMixedX=undefined
"""  # Trace shared by the tested SWF 7 and 8 projectors.
MALFORMED_LITERAL_CASES = (
    (b"\x80", (128,)),
    (b"A\xc5", (65,)),
    (b"\xc2AB", (65533, 66)),
    (b"\xe2AB", (65533,)),
    (b"\xe2A", ()),
    (b"\xc0\xaf", (47,)),
    (b"\xe0\x80\x81", (1,)),
    (b"\xf5\x80\x80\x80", (65533,)),
    (b"\xfeABCDEF", (65533, 70)),
)
for raw, units in MALFORMED_LITERAL_CASES:
    for kind in ("Push", "Pool"):
        label = kind + raw.hex()
        REFERENCE += f"{label}Length={len(units)}\n"
        REFERENCE += "".join(f"{label}Unit{index}={unit}\n" for index, unit in enumerate(units))
REFERENCE += "embeddedNullPoolLength=1\nembeddedNullPoolFirst=65\n"
DIRECT_ZERO_CASES = (
    ("twoByte", b"A\xc0\x80B", (65,), (65, 0, 66)),
    ("threeByte", b"A\xe0\x80\x80B", (65,), (65, 0, 66)),
    ("surrogate", b"\xc0\x80\xed\xa0\x80A", (), (0, 55296, 65)),
    ("last", b"A\xc0\x80", (65,), (65,)),
    ("twoLast", b"A\xc0\x80\xc0\x80", (65,), (65, 0)),
    ("incompleteTail", b"A\xc0\x80\xe0A", (65,), (65, 0)),
)


def direct_zero_reference(profile):
    """EN: Describe counted literals measured in the requested projector generation.
    RU: Описать измеренные литералы со счётчиком для выбранной версии плеера.
    """
    trace = ""
    for label, _, older, newer in DIRECT_ZERO_CASES:
        units = newer if profile >= VERSION_MAX else older
        trace += f"{label}Length={len(units)}\n"
        trace += "".join(f"{label}Unit{i}={units[i] if i < len(units) else 'NaN'}\n" for i in range(3))
    return trace


LITERAL_REFERENCE = {version: REFERENCE + direct_zero_reference(version) for version in (VERSION_MIN, VERSION_MAX)}
SEMANTICS_REFERENCE = """resolverClip=inherited
resolverNumber=inherited
resolverObject=undefined
resolverNull=undefined
resolverUndefined=undefined
qualifiedLocal=PQR
nativeType=function
nativeEmpty=NaN
nativeAbs=3
coerced=A
caught=A
finally=done
"""
FLASH7_SEMANTICS_REFERENCE = SEMANTICS_REFERENCE.replace("=inherited", "=undefined")
DISPLAY_REFERENCE = """present0=IPN
present5=IPN
present13=IPS
present15=IP
present20=IPN
present99=IPN
missing0=IP
missing5=IP
missing13=IP
missing15=IP
missing20=IP
missing99=IP
x=5
name=renamed
stageFocus=true
childFocus=null
stageFocusAfter=false
childFocusAfter=true
childFocusReset=null
initialBuffer=5
rootBufferAfter=-2
childBufferAfter=-2
ignoredBuffer=-2
infiniteBuffer=0
"""
FRAME_CALL_CASES = (
    ("rootExact", "Main", "root2"), ("rootFold", "mAIN", "root2"), ("duplicate", "MAIN", "root2"),
    ("number", 2, "root2"), ("numberString", "2", "root2"), ("exponent", "2e0", "-"),
    ("numberDot", "2.0", "-"), ("leadingSpace", " 2", "root2"), ("trailingSpace", "2 ", "-"),
    ("colon", ":Main", "root2"), ("absoluteRoot", "/:Main", "root2"),
    ("colonChild", "child:Child", "clip2"), ("childFold", "child:cHILD", "clip2"),
    ("absoluteChild", "/child:Child", "clip2"), ("dotChild", "child.Child", "clip2"),
    ("absoluteDot", "/child.Child", "clip2"), ("numericChild", "child.2", "clip2"),
    ("slash", "child/Child", "-"), ("absoluteSlash", "/child/Child", "-"), ("colonFloat", "child:2.0", "-"),
    ("dotRoot", "_root.Main", "root2"), ("labelSlash", "slash/name", "root3"), ("labelDot", "Dot.Label", "-"),
    ("null", None, "-"), ("empty", "", "-"), ("invalid", "missing:Child", "-"),
    ("unicodeExact", "Äbc", "root7"), ("unicodeFold", "äbc", "-"),
    ("signed", "+2", "root2"), ("leadingSigned", " +2", "root2"),
    ("negativeWrap", "-4294967294", "root2"), ("largeText", "4294967298", "root2"), ("largeText16", "65538", "-"),
    ("hex", "0x2", "-"), ("leadingZero", "02", "root2"), ("tab", "\t2", "root2"), ("lf", "\n2", "root2"),
    ("cr", "\r2", "root2"), ("vertical", "\v2", "-"), ("form", "\f2", "-"), ("nbsp", "\u00a02", "-"),
    ("negativeLiteral", -4294967294.0, "root2"), ("fractionLiteral", 2.5, "-"),
)
FRAME_CALL_REFERENCE = "".join(f"{key}={result}\n" for key, _, result in FRAME_CALL_CASES)
FRAME_CALL_REFERENCE += "withPath=-\nplayhead=1\nchildPlayhead=1\n"


def action(code, data):
    """EN: Encode a long AVM1 action with data. RU: Записать длинное действие AVM1 с data."""
    return struct.pack("<BH", code, len(data)) + data


def text(value):
    """EN: Encode a literal or surrogate pair for the SWF reader. RU: Закодировать литерал или пару."""
    return value.encode("utf-8", errors="surrogatepass") + b"\0"


def push(*items):
    """EN: Push string or integer operands in order. RU: Положить строки или числа в указанном порядке."""
    return action(0x96, b"".join(
        b"\0" + text(value) if isinstance(value, str) else struct.pack("<Bi", 7, value)
        for value in items
    ))


def get(key):
    """EN: Emit GetVariable for key. RU: Выдать GetVariable для key."""
    return push(key) + b"\x1c"


def assign(key, value):
    """EN: Emit assignment to key using value bytecode. RU: Присвоить результат value переменной key."""
    return push(key) + value + b"\x1d"


def member(owner, key):
    """EN: Read key on the object produced by owner bytecode. RU: Прочитать key у объекта owner."""
    return owner + push(key) + b"\x4e"


def character(source, index):
    """EN: Read charCodeAt(index) from source bytecode. RU: Прочитать charCodeAt(index) из source."""
    return push(index, 1) + source + push("charCodeAt") + b"\x52"


def report(key, value):
    """EN: Append value with its key to the movie trace. RU: Добавить value и ключ в трассу фильма."""
    return assign("record", get("record") + push(key + "=") + b"\x47" + value + b"\x47" + push("\n") + b"\x47")


def tag(code, body=b""):
    """EN: Encode a counted SWF tag with body bytes. RU: Закодировать тег SWF с телом body."""
    if len(body) < 63:
        return struct.pack("<H", code << 6 | len(body)) + body
    return struct.pack("<HI", code << 6 | 63, len(body)) + body


def literal_actions():
    code = action(0x88, struct.pack("<H", 1) + text(SCALAR))
    code += report("scalarLength", member(push(SCALAR), "length"))
    code += report("scalarFirst", character(push(SCALAR), 0))
    code += report("pairLength", member(push(PAIR), "length"))
    code += report("pairFirst", character(push(PAIR), 0))
    code += report("pairSecond", character(push(PAIR), 1))
    code += report("poolFirst", character(action(0x96, b"\x08\x00"), 0))
    code += report("bmpBeforeScalar", push(BMP, SCALAR) + b"\x48")
    code += report("pairBeforeBmp", push(PAIR, BMP) + b"\x29")

    code += push(9, "clip", 2) + get("_root") + push("createEmptyMovieClip") + b"\x52\x17"
    for label, name in (("X", "_X"), ("Rotation", "_rOtaTION"), ("Root", "_RoOt"), ("Parent", "_PaReNt"),
                        ("Width", "_WiDtH"), ("Target", "_TaRgEt"), ("Name", "_nAmE")):
        code += report("mixed" + label, member(get("clip"), name))
    code += report("mixedXPath", get("clip._X"))
    code += get("clip") + push("_X", 12) + b"\x4f"
    code += report("canonicalX", member(get("clip"), "_x"))
    code += report("mixedXAfterWrite", member(get("clip"), "_X"))
    code += assign("clip._X", push(18))
    code += report("canonicalXAfterPathWrite", member(get("clip"), "_x"))
    code += push("plain", 0, "Object") + b"\x40\x1d"
    code += get("plain") + push("_x", 7) + b"\x4f"
    code += report("plainMixedX", member(get("plain"), "_X"))

    pool_operand = action(0x96, b"\x08\x00")
    for raw, units in MALFORMED_LITERAL_CASES:
        code += action(0x88, struct.pack("<H", 1) + raw + b"\0")
        for kind, operand in (("Push", action(0x96, b"\0" + raw + b"\0")), ("Pool", pool_operand)):
            label = kind + raw.hex()
            code += report(label + "Length", member(operand, "length"))
            for index in range(len(units)):
                code += report(f"{label}Unit{index}", character(operand, index))
    code += action(0x88, b"\x01\0A\xc0\x80B\0")
    code += report("embeddedNullPoolLength", member(pool_operand, "length"))
    code += report("embeddedNullPoolFirst", character(pool_operand, 0))
    for label, raw, _, _ in DIRECT_ZERO_CASES:
        operand = action(0x96, b"\0" + raw + b"\0")
        code += report(label + "Length", member(operand, "length"))
        for index in range(3):
            code += report(f"{label}Unit{index}", character(operand, index))
    return code


def function(name, body):
    """EN: Define a parameterless function. RU: Объявить функцию без параметров."""
    return action(0x9B, text(name) + struct.pack("<HH", 0, len(body))) + body


def call(name, *args):
    """EN: Call a named function with encoded operands. RU: Вызвать именованную функцию с операндами."""
    return b"".join(reversed(args)) + push(len(args), name) + b"\x3d"


def object_value():
    return push(0, "Object") + b"\x40"


def set_member(owner, key, value):
    return get(owner) + push(key) + value + b"\x4f"


def semantics_actions():
    """EN: Exercise resolver inheritance, callable locals and Math catch boundaries.
    RU: Проверить наследование обработчика, вызов локальной функции и границы catch в Math.
    """
    code = assign("base", object_value()) + assign("obj", object_value())
    code += set_member("base", "__resolve", function("", push("inherited") + b"\x3e"))
    code += set_member("obj", "__proto__", get("base"))
    values = (("Clip", get("_root")), ("Number", push(42)), ("Object", object_value()),
              ("Null", action(0x96, b"\x02")), ("Undefined", action(0x96, b"\x03")))
    for label, value in values:
        code += set_member("obj", "__resolve", value)
        code += report("resolver" + label, member(get("obj"), "missing"))

    code += function("read", member(get("this"), "/:pqr") + b"\x3e")
    locals_code = push("/:pqr", "PQR") + b"\x3c" + push("read") + get("read") + b"\x3c"
    code += function("localCall", locals_code + call("read") + b"\x3e")
    code += report("qualifiedLocal", call("localCall"))

    code += assign("unknownMath", push(50, 200, 2) + get("_global") + push("ASnative") + b"\x52")
    code += report("nativeType", get("unknownMath") + b"\x44")
    code += report("nativeEmpty", call("unknownMath"))
    code += assign("nativeAbs", call("ASnative", push(200), push(0)))
    code += report("nativeAbs", call("nativeAbs", push(-3)))
    code += assign("coercion", object_value())
    code += set_member("coercion", "valueOf", function("", report("coerced", push("A")) + push("A") + b"\x2a"))
    try_body = report("callReturned", call("unknownMath", get("coercion")))
    branch_to_end = action(0x99, struct.pack("<h", 0))
    catch_body = report("caught", get("e")) + branch_to_end
    finally_body = report("finally", push("done")) + branch_to_end
    try_header = struct.pack("<BHHH", 3, len(try_body), len(catch_body), len(finally_body)) + text("e")
    return code + action(0x8F, try_header) + try_body + catch_body + finally_body


def display_actions():
    """EN: Trace indexed write coercions and named legacy settings for root and a child.
    RU: Проследить индексные записи и общие настройки для корня и дочернего клипа.
    """
    null = action(0x96, b"\x02")
    write = b"\x23"
    code = assign("selector", object_value()) + assign("target", object_value()) + assign("input", object_value())
    for owner, method, label, value in (
        ("selector", "valueOf", "I", get("index")),
        ("target", "toString", "P", get("path")),
        ("input", "valueOf", "N", push(5)),
        ("input", "toString", "S", push("renamed")),
    ):
        note = assign("sequence", get("sequence") + push(label) + b"\x47")
        code += set_member(owner, method, function("", note + value + b"\x3e"))
    for label, path in (("present", "/"), ("missing", "noSuchClip")):
        code += assign("path", push(path))
        for index in (0, 5, 13, 15, 20, 99):
            code += assign("index", push(index)) + assign("sequence", push(""))
            code += get("target") + get("selector") + get("input") + write
            code += report(label + str(index), get("sequence"))
    root = get("_root")
    child = get("clip")
    code += report("x", member(root, "_x")) + report("name", member(root, "_name"))
    code += push(9, "clip", 2) + root + push("createEmptyMovieClip") + b"\x52\x17"
    code += report("stageFocus", member(root, "_focusrect"))
    code += report("childFocus", member(child, "_focusrect"))
    code += push("/", 17, 0) + write + push("/clip", 17, "text") + write
    code += report("stageFocusAfter", member(root, "_focusrect"))
    code += report("childFocusAfter", member(child, "_focusrect"))
    code += set_member("clip", "_focusrect", null)
    code += report("childFocusReset", push("/clip", 17) + b"\x22")
    code += report("initialBuffer", member(root, "_soundbuftime"))
    code += push("/clip", 18, "-2.75") + write
    code += report("rootBufferAfter", member(root, "_soundbuftime"))
    code += report("childBufferAfter", member(child, "_soundbuftime"))
    code += set_member("_root", "_soundbuftime", push("invalid"))
    code += report("ignoredBuffer", push("/clip", 18) + b"\x22")
    code += set_member("_root", "_soundbuftime", get("Infinity"))
    return code + report("infiniteBuffer", push("/clip", 18) + b"\x22")


def start_trace(origin):
    """EN: Initialize the trace and identify the projector when posting it.
    RU: Подготовить трассу и указать версию проектора при отправке."""
    code = assign("record", push(""))
    if origin is not None:
        code += report("version", get(PROBE_VERSION))
    return code


def emit_trace(origin):
    """EN: Emit the accumulated trace locally or post it to the capture server.
    RU: Вывести собранную трассу локально или отправить на сервер проверки."""
    if origin is None:
        return get("record") + b"\x26"
    code = push("answer", 0, "LoadVars") + b"\x40\x1d"
    code += get("answer") + push("log") + get("record") + b"\x4f"
    code += push("POST") + get("answer") + push(origin + "/trace", 3) + get("answer")
    return code + push("sendAndLoad") + b"\x52\x17"


def make_swf(version, count, tags):
    """EN: Wrap root tags and their frame count in a small uncompressed SWF.
    RU: Завернуть корневые теги и число кадров в небольшой несжатый SWF."""
    header = b"\x78\x00\x00\x05\x00\x00\x00\x28\x00" + struct.pack("<HH", 12 * 256, count)
    attributes = tag(69, b"\x01\0\0\0") if version == VERSION_MAX else b""
    body = header + attributes + tags + tag(0)
    return b"FWS" + bytes((version,)) + struct.pack("<I", len(body) + 8) + body


def movie(version, origin=None, actions=literal_actions):
    """EN: Generate one SWF frame with a POST trace or local Trace.
    RU: Собрать один кадр SWF с передачей трассы через POST или Trace."""
    code = start_trace(origin) + actions() + emit_trace(origin)
    return make_swf(version, 1, tag(12, code + b"\x07\0") + tag(1))


def frame(label, code):
    """EN: Encode a frame, optional authored label and one DoAction block.
    RU: Закодировать кадр с необязательной меткой и блоком DoAction."""
    prefix = tag(43, text(label)) if label is not None else b""
    return prefix + tag(12, code + b"\0") + tag(1)


def call_frame(operand):
    """EN: Push the specified frame selector and invoke ActionCall.
    RU: Положить аргумент вызова кадра и выполнить ActionCall."""
    if operand is None:
        value = action(0x96, b"\x02")
    elif isinstance(operand, float):
        raw = struct.pack("<d", operand)
        value = action(0x96, b"\x06" + raw[4:] + raw[:4])
    else:
        value = push(operand)
    return value + action(0x9E, b"")


def frame_call_movie(version, origin=None):
    """EN: Test legacy selector syntax without changing either timeline's playhead.
    RU: Проверить синтаксис выбора кадра без перемещения указателей обеих шкал."""
    child = tag(39, struct.pack("<HH", 1, 2) + frame(None, b"\x07") +
                frame("Child", set_member("_root", "marker", push("clip2"))) + tag(0))
    place = tag(26, b"\x26" + struct.pack("<HH", 1, 1) + b"\0child\0")
    code = start_trace(origin)
    for key, value, _ in FRAME_CALL_CASES:
        code += set_member("_root", "marker", push("-")) + call_frame(value) + report(key, get("marker"))
    code += assign("scope", push("alias") + get("child") + push(1) + b"\x43")
    inside = call_frame("alias:Child")
    code += set_member("_root", "marker", push("-")) + get("scope") + action(0x94, struct.pack("<H", len(inside)))
    code += inside + report("withPath", get("marker"))
    code += report("playhead", member(get("_root"), "_currentframe"))
    code += report("childPlayhead", member(get("child"), "_currentframe"))
    frames = frame(None, code + emit_trace(origin) + b"\x07")
    for number, label in enumerate(("Main", "slash/name", "Dot.Label", None, "MAIN", "Äbc"), start=2):
        frames += frame(label, set_member("_root", "marker", push(f"root{number}")))
    return make_swf(version, 7, child + place + frames)


BOUNDS_FIELDS = ("xMin", "yMin", "xMax", "yMax")
BOUNDS_CASES = (
    ("triangle", "_root", "getBounds", (68.2, 18.2, 131.8, 81.8)),
    ("triangle", "_root", "getRect", (68.2, 18.2, 131.8, 81.8)),
    ("stroke", "_root", "getBounds", (57.55, 7.55, 142.45, 92.45)),
    ("stroke", "_root", "getRect", (68.2, 18.2, 131.8, 81.8)),
    ("hairline", "_root", "getBounds", (68.2, 18.2, 131.8, 81.8)),
    ("hairline", "hairline", "getBounds", (-12, -12, 12, 12)),
    ("parent", "_root", "getBounds", (83.85, -13.65, 116.25, 19.5)),
    ("parent", "parent", "getBounds", (-10, -10, 13, 15)),
    ("slanted", "_root", "getBounds", (60.5, 18, 89, 66)),
    ("slanted", "_root", "getRect", (60.5, 18, 89, 66)),
)  # Measured in Macromedia Flash Player 8.0.22.0.
BOUNDS_REFERENCE = {
    VERSION_MAX: "".join(f"{clip}.{target}.{method}.{field}={value}\n" for clip, target, method, values in BOUNDS_CASES
                         for field, value in zip(BOUNDS_FIELDS, values))
}


def draw_box_probe(clip, points, width=None):
    """EN: Draw a filled polygon or stroked line and keep its authored envelope.
    RU: Нарисовать залитый многоугольник или линию с авторскими границами.
    """
    def command(name, *args):
        return push(*reversed(args), len(args)) + get(clip) + push(name) + b"\x52\x17"

    code = command("beginFill", 255, 100) if width is None else command("lineStyle", width, 255, 100)
    code += command("moveTo", *points[0])
    for point in points[1:]:
        code += command("lineTo", *point)
    return code + (command("endFill") if width is None else b"")


def bounds_movie(version, origin=None):
    """EN: Query local and projected bounds for fills, strokes and nested children.
    RU: Проверить локальные и преобразованные границы заливок, штрихов и дочерних клипов.
    """
    code = start_trace(origin)
    for depth, name in enumerate(("triangle", "stroke", "hairline", "parent"), 2):
        code += push(depth, name, 2) + get("_root") + push("createEmptyMovieClip") + b"\x52\x17"
        if name == "parent":
            code += set_member(name, "_rotation", push(30)) + set_member(name, "_x", push(100))
            for child, pos in (("first", -10), ("second", 10)):
                code += push(pos + 15, child, 2) + get(name) + push("createEmptyMovieClip") + b"\x52\x17"
                code += draw_box_probe(name + "." + child, ((pos, pos), (pos + 3, pos), (pos + 3, pos + 5)))
            continue
        for key, value in (("_x", 100), ("_y", 50), ("_xscale", 150), ("_yscale", 225), ("_rotation", 45)):
            code += set_member(name, key, push(value))
        if name == "triangle":
            code += draw_box_probe(name, ((-12, -12), (12, -12), (12, 12)))
        else:
            code += draw_box_probe(name, ((-12, -12), (12, 12)), 8 if name == "stroke" else 0)
    code += draw_box_probe("slanted", ((-12, -8), (12, -8), (12, 10)))
    for clip, target, method, _ in BOUNDS_CASES:
        code += assign("result", get(target) + push(1) + get(clip) + push(method) + b"\x52")
        for field in BOUNDS_FIELDS:
            code += report(f"{clip}.{target}.{method}.{field}", member(get("result"), field))
    # Authored matrix [1 0.5 -0.25 2 75 40], with translation in twips.
    matrix = bytes.fromhex("d04000080003220003c00062ee1900")
    child = tag(39, struct.pack("<HH", 1, 1) + tag(1) + tag(0))
    place = tag(26, b"\x26" + struct.pack("<HH", 1, 1) + matrix + b"slanted\0")
    return make_swf(version, 1, child + place + frame(None, code + emit_trace(origin) + b"\x07"))


def capture(version, command, make_movie=movie):
    """EN: Run command against the SWF on loopback and return its posted trace.
    RU: Запустить command с SWF на loopback и вернуть присланную трассу.
    """
    posted = threading.Event()
    results = []

    class Handler(BaseHTTPRequestHandler):
        """EN: Expose one movie and receive its trace. RU: Выдать фильм и принять трассу."""

        def log_message(self, fmt, *args):
            """EN: Silence request logs. RU: Не печатать журналы запросов."""

        def do_GET(self):
            """EN: Serve a counted SWF body. RU: Передать тело SWF известного размера."""
            if self.path != "/test.swf":
                self.send_error(404)
                return
            self.send_response(200)
            self.send_header("Content-Type", "application/x-shockwave-flash")
            self.send_header("Content-Length", str(len(data)))
            self.end_headers()
            self.wfile.write(data)

        def do_POST(self):
            """EN: Read the bounded form trace. RU: Прочитать ограниченное поле формы."""
            size = int(self.headers.get("Content-Length", "0"))
            if self.path != "/trace" or not 0 < size <= 16384:
                self.send_error(400)
                return
            results.extend(parse_qs(self.rfile.read(size).decode()).get("log", []))
            self.send_response(200)
            self.send_header("Content-Length", "0")
            self.end_headers()
            posted.set()

    with ThreadingHTTPServer(("127.0.0.1", 0), Handler) as server:
        origin = f"http://127.0.0.1:{server.server_port}"
        data = make_movie(version, origin)
        thread = threading.Thread(target=server.serve_forever)
        thread.start()
        player = None
        try:
            env = dict(os.environ, SDL_VIDEODRIVER="dummy", SDL_RENDER_DRIVER="software", NO_PROXY="127.0.0.1")
            player = subprocess.Popen([*command, origin + "/test.swf"], env=env)
            if not posted.wait(22) or len(results) != 1:
                raise RuntimeError(f"No unambiguous trace from SWF {version}, result {player.poll()}")
            return results[0]
        finally:
            if player is not None and player.poll() is None:
                player.terminate()
                try:
                    player.wait(timeout=3)
                except subprocess.TimeoutExpired:
                    player.kill()
                    player.wait()
            server.shutdown()
            thread.join()


def check_runner(runner, make_movie, reference):
    """EN: Verify the selected SWF versions with exact trace bytes from runner.
    RU: Проверить выбранные версии SWF с точным сравнением трассы.
    """
    with tempfile.TemporaryDirectory() as directory:
        path = Path(directory) / "avm1-properties.swf"
        references = reference if isinstance(reference, dict) else {v: reference for v in (VERSION_MIN, VERSION_MAX)}
        for version, expected in references.items():
            path.write_bytes(make_movie(version))
            trace = subprocess.check_output([runner, "--timeline", "1", path], timeout=15)
            if trace != (expected + "\n").encode():
                raise RuntimeError(f"Unexpected SWF {version} output\n{trace.decode(errors='replace')}")


def main():
    """EN: Run the local trace tool or an HTTP projector. RU: Запустить трассировку или проектор через HTTP."""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", type=int, choices=range(VERSION_MIN, VERSION_MAX + 1), default=VERSION_MAX)
    probes = parser.add_mutually_exclusive_group()
    probes.add_argument("--semantics", dest="probe", action="store_const", const="semantics",
                        help="compare resolver, scope and Math behavior")
    probes.add_argument("--display", dest="probe", action="store_const", const="display",
                        help="compare indexed writes and legacy display settings")
    probes.add_argument("--frame-call", dest="probe", action="store_const", const="frame_call",
                        help="compare ActionCall frame selectors and playheads")
    probes.add_argument("--bounds", dest="probe", action="store_const", const="bounds",
                        help="compare projected Flash 8 clip bounds and rectangles")
    runner = parser.add_mutually_exclusive_group(required=True)
    runner.add_argument("--runner")
    runner.add_argument("--command", nargs=argparse.REMAINDER)
    options = parser.parse_args()
    checks = {
        "literals": (movie, LITERAL_REFERENCE),
        "semantics": (partial(movie, actions=semantics_actions), SEMANTICS_REFERENCE),
        "display": (partial(movie, actions=display_actions), DISPLAY_REFERENCE),
        "frame_call": (frame_call_movie, FRAME_CALL_REFERENCE),
        "bounds": (bounds_movie, BOUNDS_REFERENCE),
    }
    make_movie, reference = checks[options.probe or "literals"]
    if options.runner:
        for generator, expected in checks.values() if not options.probe else [(make_movie, reference)]:
            check_runner(options.runner, generator, expected)
        return
    if not options.command:
        parser.error("--command requires a projector or player")
    if options.probe == "bounds" and options.version != VERSION_MAX:
        parser.error("--bounds requires --version 8")
    trace = capture(options.version, options.command, make_movie)
    identity, separator, body = trace.partition("\n")
    if options.probe == "semantics" and identity.partition(" ")[2].startswith("7,"):
        reference = FLASH7_SEMANTICS_REFERENCE
    if isinstance(reference, dict):
        profile = options.version
        if options.probe is None:
            player_version = identity.partition(" ")[2].split(",", 1)[0]
            if player_version in (str(VERSION_MIN), str(VERSION_MAX)):
                profile = int(player_version)
        reference = reference[profile]
    if not identity.startswith("version=") or not separator or body != reference:
        raise RuntimeError(f"Unexpected SWF {options.version} output\n{trace}")
    print(trace, end="")


if __name__ == "__main__":
    main()
