"""Exercise the optional C89 runner with generated two-frame FWS/CWS inputs."""

import pathlib
import struct
import subprocess
import sys
import tempfile
import zlib

runner = str(pathlib.Path(sys.argv[1]).resolve())


def tag(code, data=b""):
    size = len(data)
    if size < 63:
        return struct.pack("<H", code << 6 | size) + data
    return struct.pack("<HI", code << 6 | 63, size) + data


def text(value):
    payload = b"\0" + value.encode("ascii") + b"\0"
    return b"\x96" + struct.pack("<H", len(payload)) + payload


def integer(value):
    return b"\x96\x05\0\x07" + struct.pack("<i", value)


def function(name, body):
    header = name.encode("ascii") + b"\0\0\0" + struct.pack("<H", len(body))
    return b"\x9b" + struct.pack("<H", len(header)) + header + body


def actions(label):
    return text("this") + b"\x1c" + text("_root") + b"\x1c\x66\x26" + text(label) + b"\x26\0"


def movie(tags, version=8):
    body = b"\x08\0" + struct.pack("<HH", 12 * 256, 2) + tags
    return b"FWS" + bytes([version]) + struct.pack("<I", len(body) + 8) + body


def run(args, code, output=None):
    result = subprocess.run([runner] + args, capture_output=True, timeout=15)
    if not (result.returncode == code):
        raise AssertionError((args, result.returncode, result.stderr))
    if output is not None:
        if not (result.stdout == output):
            raise AssertionError((args, result.stdout))
    if code:
        if not (result.stderr):
            raise AssertionError(
                "condition check failed: flashVM/scripts/test_reference_runner.py:37"
            )
    else:
        if not (not result.stderr):
            raise AssertionError(
                "condition check failed: flashVM/scripts/test_reference_runner.py:39"
            )


with tempfile.TemporaryDirectory() as directory:
    root = pathlib.Path(directory)
    # EN: Open and advance early uncompressed timelines with no ActionScript.
    # RU: Открыть и продвинуть ранние несжатые таймлайны без ActionScript.
    early = tag(9, b"\x12\x34\x56") + tag(1) + tag(9, b"\x56\x34\x12") + tag(1) + tag(0)
    for version in (1, 2, 3):
        path = root / f"timeline-v{version}.swf"
        path.write_bytes(movie(early, version))
        run(["--timeline", "2", str(path)], 0, b"")

    raw = movie(
        tag(9, b"\x12\x34\x56")
        + tag(12, actions("one"))
        + tag(1)
        + tag(12, actions("two"))
        + tag(1)
        + tag(0)
    )
    for name, data in [("fws", raw), ("cws", b"C" + raw[1:8] + zlib.compress(raw[8:]))]:
        path = root / (name + ".swf")
        path.write_bytes(data)
        run([str(path)], 0, b"false\none\nfalse\ntwo\n")
        run(["--timeline", "1", str(path)], 0, b"true\none\n")
        run(["--timeline", "2", str(path)], 0, b"true\none\ntrue\ntwo\n")
        for ticks in ["0", "-1", "+1", "10001", "999999999999999999", "1x", ""]:
            run(["--timeline", ticks, str(path)], 2, b"")
    bad = root / "bad.swf"
    bad.write_bytes(raw[:-1])
    run(["--timeline", "1", str(bad)], 1, b"")
    bad.write_bytes(movie(tag(83) + tag(1) + tag(1) + tag(0)))
    run(["--timeline", "1", str(bad)], 1, b"")
    run([], 2, b"")
    run(["--device-font"], 2, b"")
    run(["--device-font", str(root / "missing.ttf"), str(path)], 1, b"")

    # SWF 5 widens action operand bytes individually. Exercise both sources
    # of strings, including a byte in the C1 range.
    pool = b"\x01\0test\xc5test\0"
    legacy = (
        b"\x88" + struct.pack("<H", len(pool)) + pool
        + b"\x96\x02\0\x08\x00" + text("length") + b"\x4e\x26"
        + b"\x96\x02\0\x08\x00\x26"
        + b"\x96\x03\0\0\x80\0\x26\0"
    )
    old = movie(tag(12, legacy) + tag(1) + tag(1) + tag(0), version=5)
    for data in [old, b"C" + old[1:8] + zlib.compress(old[8:])]:
        path = root / "legacy-encoding.swf"
        path.write_bytes(data)
        for mode in [[], ["--timeline", "1"]]:
            run([*mode, str(path)], 0, "9\ntestÅtest\n\x80\n".encode("utf-8"))

    # Original Flash 7/8 on byte-encoded movies counts and reads the widened bytes.
    # Оригинальные Flash 7/8 считают и читают расширенные байты в старых SWF.
    byte_literal = b"\x96\x04\0\0\xc5\x80\0"
    legacy_chars = b"".join(byte_literal + bytes((opcode, 0x26)) for opcode in (0x14, 0x31, 0x32, 0x36))
    legacy_chars += byte_literal + integer(2) + integer(1) + b"\x35\x32\x26"
    legacy_chars += integer(8364) + b"\x33\x26" + integer(8364) + b"\x37\x26"
    legacy_chars += integer(65537) + b"\x37\x14\x26\0"
    for version in (4, 5):
        path = root / "legacy-character-actions.swf"
        path.write_bytes(movie(tag(12, legacy_chars) + tag(1) + tag(1) + tag(0), version=version))
        run(["--timeline", "1", str(path)], 0, "2\n2\n197\n197\n128\n¬\n ¬\n0\n".encode("utf-8"))

    wide_chars = integer(0xd800) + b"\x33\x32\x26" + integer(0xdfff) + b"\x37\x36\x26\0"
    for version in (6, 7, 8):
        path = root / "wide-character-actions.swf"
        path.write_bytes(movie(tag(12, wide_chars) + tag(1) + tag(1) + tag(0), version=version))
        run(["--timeline", "1", str(path)], 0, b"55296\n57343\n")

    numeric = integer(1) * 2 + b"\x49\x26" + integer(4) + integer(0) + b"\x0d\x26"
    legacy = numeric + function("legacy", numeric) + integer(0) + text("legacy") + b"\x3d\x17" + numeric + b"\0"
    path = root / "legacy-function.swf"
    path.write_bytes(movie(tag(12, legacy) + tag(1) + tag(1) + tag(0), version=4))
    run(["--timeline", "1", str(path)], 0, b"1\n#ERROR#\ntrue\nInfinity\n1\n#ERROR#\n")

    # Original players reject incomplete numeric setting strings even in SWF 4.
    # Оригинальные плееры отклоняют неполные числа в настройках и для SWF 4.
    settings = b""
    for selector, value in [(16, "bad"), (17, "bad"), (18, "bad"), (18, "12suffix"), (18, "2.75")]:
        property_key = text("") + integer(selector)
        settings += property_key + text(value) + b"\x23" + property_key + b"\x22\x26"
    path = root / "legacy-settings.swf"
    path.write_bytes(movie(tag(12, settings + b"\0") + tag(1) + tag(1) + tag(0), version=4))
    run(["--timeline", "1", str(path)], 0, b"1\n1\n5\n5\n2\n")

    inner = text("binding") + b"\x1c\x26" + text("binding") + text("changed") + b"\x1d"
    outer = text("binding") + text("captured") + b"\x3c" + function("", inner) + b"\x3e"
    legacy = function("make", outer)
    legacy += text("clip") + b"\x1c" + text("binding") + text("clip value") + b"\x4f"
    legacy += text("clip") + b"\x1c" + text("method") + integer(0) + text("make") + b"\x3d\x4f"
    legacy += integer(0) + text("clip") + b"\x1c" + text("method") + b"\x52\x17"
    legacy += text("clip") + b"\x1c" + text("binding") + b"\x4e\x26\0"
    sprite = tag(39, struct.pack("<HH", 1, 1) + tag(1) + tag(0))
    place = tag(26, b"\x26" + struct.pack("<HH", 1, 1) + b"\0clip\0")
    path = root / "legacy-scope.swf"
    path.write_bytes(movie(sprite + place + tag(12, legacy) + tag(1) + tag(1) + tag(0), version=5))
    run(["--timeline", "1", str(path)], 0, b"clip value\nchanged\n")

with tempfile.TemporaryDirectory() as directory:
    path = pathlib.Path(directory) / "command.swf"

    def command(url, flags=None):
        if flags is None:
            payload = url.encode("ascii") + b"\0\0"
            request = b"\x83" + struct.pack("<H", len(payload)) + payload
        else:
            request = text(url) + text("") + b"\x9a\x01\0" + bytes([flags])
        code = text("before") + b"\x26" + request + text("after") + b"\x26\0"
        return movie(tag(12, code) + tag(1) + tag(1) + tag(0))

    path.write_bytes(command("FSCommand:quit"))
    run([str(path)], 1, b"before\n")
    run(["--acknowledge-quit", str(path)], 0, b"before\nafter\n")
    run(["--acknowledge-quit", "--timeline", "1", str(path)], 0, b"before\nafter\n")
    path.write_bytes(command("FSCOMMAND:QUIT", 0))
    run(["--acknowledge-quit", str(path)], 0, b"before\nafter\n")
    for url, flags in [
        ("fscommand:quitX", None),
        ("https://example.invalid/", None),
        ("fscommand:quit", 1),
    ]:
        path.write_bytes(command(url, flags))
        run(["--acknowledge-quit", str(path)], 1, b"before\n")
    run(["--acknowledge-quit"], 2, b"")
