"""Independent format/linker acceptance; no compiler/Coco-R/VM dependency."""

from pathlib import Path
import os, struct, subprocess, sys, tempfile
import zlib

EXE = sys.argv[1]
checks = 0


def call(*args, good=True):
    global checks
    r = subprocess.run([EXE, *map(str, args)], capture_output=True, timeout=15)
    checks += 1
    if not (r.returncode == (0 if good else 1)):
        raise AssertionError((args, r.returncode, r.stderr))
    if not (b"ERROR: AddressSanitizer" not in r.stderr and b"runtime error:" not in r.stderr):
        raise AssertionError("condition check failed: linker/tests/check.py:15")
    return r


def object(name, code, flags=0):
    body = name.encode() + code
    h = 2166136261
    for x in body:
        h = ((h ^ x) * 16777619) & 0xFFFFFFFF
    return b"SWO1" + struct.pack("<IIIII", 1, flags, len(name), len(code), h) + body


def trace(text):
    data = b"\0" + text.encode() + b"\0"
    return b"\x96" + struct.pack("<H", len(data)) + data + b"\x26\0"


# EN: Build an anonymous method with independent names and action bytes.
# RU: Собрать анонимный метод с независимыми именами и байтами действий.
def define_function(body, parameters=()):
    names = b"".join(name + b"\0" for name in parameters)
    header = b"\0" + struct.pack("<H", len(parameters)) + names + struct.pack("<H", len(body))
    return b"\x9b" + struct.pack("<H", len(header) + len(body)) + header + body


def decode_cws(data):
    if data[:4] != b"CWS\x08":
        raise AssertionError("default output must be a CWS version 8 movie")
    stream = zlib.decompressobj()
    body = stream.decompress(data[8:])
    if (not stream.eof or stream.unused_data or
            struct.unpack_from("<I", data, 4)[0] != 8 + len(body)):
        raise AssertionError("invalid zlib stream or uncompressed SWF length")
    return data[:8] + body


def tags(data):
    data = decode_cws(data)
    n = data[8] >> 3
    pos = 8 + (5 + 4 * n + 7) // 8 + 4
    result = []
    while pos < len(data):
        record = struct.unpack_from("<H", data, pos)[0]
        pos += 2
        n = record & 63
        if n == 63:
            n = struct.unpack_from("<I", data, pos)[0]
            pos += 4
        if not (n <= len(data) - pos):
            raise AssertionError("condition check failed: linker/tests/check.py:44")
        result.append((record >> 6, data[pos : pos + n]))
        pos += n
    if not (result[-2:] == [(1, b""), (0, b"")]):
        raise AssertionError("condition check failed: linker/tests/check.py:47")
    return result


with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    a = p / "a.swo"
    b = p / "b.swo"
    out = p / "out.swf"
    lib = p / "lib.swa"
    a.write_bytes(object("alpha", trace("first")))
    b.write_bytes(object("beta", trace("second")))
    call("link", out, a, b)
    if not (
        [body for tag, body in tags(out.read_bytes()) if tag == 12]
        == [trace("first"), trace("second")]
    ):
        raise AssertionError("condition check failed: linker/tests/check.py:60")
    expected = out.read_bytes()
    call("link", out, "--uncompressed", a, b)
    if out.read_bytes() != b"F" + decode_cws(expected)[1:]:
        raise AssertionError("uncompressed mode must write the same movie body with an FWS header")
    call("archive", lib, a, b)
    call("link", out, lib)
    if not (out.read_bytes() == expected):
        raise AssertionError("condition check failed: linker/tests/check.py:67")
    call("link", out, b, a)
    if not (
        [body for tag, body in tags(out.read_bytes()) if tag == 12]
        == [trace("second"), trace("first")]
    ):
        raise AssertionError("condition check failed: linker/tests/check.py:69")
    for argv in [("link", out, a, a), ("link", out, a, lib), ("archive", lib, a, a)]:
        target = Path(argv[1])
        target.write_bytes(b"preserve")
        call(*argv, good=False)
        if not (target.read_bytes() == b"preserve"):
            raise AssertionError("condition check failed: linker/tests/check.py:77")
    malformed = [
        b"",
        b"SWO1",
        object("a", b"\0\0"),
        object("a", b"\x99\x02\0\xfd\xff\0"),
        object("a", b"\x96\x04\0\0bad\0"),
        object("a", b"\x96\xff\xff\0"),
        object("a", b"\x96\x03\0\0a\0"),
        object("a", b"\xff\0\0\0"),
        object("a", b"\0", flags=2),
        object("bad-name", b"\0"),
        object("a", trace("ok")) + b"trailing",
        b"SWA1" + struct.pack("<II", 1, 1),
        b"SWA1" + struct.pack("<II", 1, 0),
        b"SWA1" + struct.pack("<III", 1, 1, 0xFFFFFFFF),
    ]
    valid = object("a", trace("ok"))
    malformed += [valid[:i] for i in range(len(valid))]
    malformed += [valid[:20] + bytes([valid[20] ^ 1]) + valid[21:]]
    for data in malformed:
        a.write_bytes(data)
        out.write_bytes(b"preserve")
        call("link", out, a, good=False)
        if not (out.read_bytes() == b"preserve"):
            raise AssertionError("condition check failed: linker/tests/check.py:101")
    branch_to_end = b"\x99\x02\0\0\0\0"
    frame = define_function(branch_to_end) + b"\x17\0"
    a.write_bytes(object("frame", frame))
    call("link", out, a)
    if [body for tag, body in tags(out.read_bytes()) if tag == 12] != [frame]:
        raise AssertionError("frame action was changed during linking")
    value_return = b"\x96\x05\0\x07\x2a\0\0\0\x3e\0"
    method = define_function(value_return, (b"operation", b"buffer", b"length")) + b"\x17\0"
    a.write_bytes(object("method", method))
    call("link", out, a)
    if [body for tag, body in tags(out.read_bytes()) if tag == 12] != [method]:
        raise AssertionError("method signature or return was changed during linking")
    closure = define_function(define_function(value_return) + b"\x17\0") + b"\x17\0"
    a.write_bytes(object("closure", closure))
    call("link", out, a)
    if [body for tag, body in tags(out.read_bytes()) if tag == 12] != [closure]:
        raise AssertionError("nested function changed during linking")
    too_deep = b"\0"
    for depth in range(6):
        too_deep = define_function(too_deep) + b"\x17\0"
    for broken in (
        b"\x99\x02\0\x08\0" + define_function(branch_to_end),
        define_function(b"\x99\x02\0\x01\0\0"),
        define_function(b"\x99\x02\0\xfa\xff\0"),
        too_deep[:-2],
        define_function(branch_to_end)[:6] + b"\0\0" + branch_to_end,
        define_function(branch_to_end)[:-1] + b"\x17",
        define_function(value_return, (b"",)),
        define_function(value_return, (b"a", b"a")),
        define_function(value_return, (b"foo.bar",)),
        define_function(value_return, (b"a", b"b", b"c", b"d", b"e", b"f", b"g", b"h", b"i")),
        value_return[:-1],
    ):
        a.write_bytes(object("frame", broken + b"\x17\0"))
        out.write_bytes(b"preserve")
        call("link", out, a, good=False)
        if out.read_bytes() != b"preserve":
            raise AssertionError("a rejected nested action overwrote the SWF")
    a.write_bytes(object("channels", trace("extension"), 1))
    out.write_bytes(b"preserve")
    call("link", out, a, good=False)
    if not (out.read_bytes() == b"preserve"):
        raise AssertionError("condition check failed: linker/tests/check.py:105")
    call("link", out, "--extensions", a)
    tags(out.read_bytes())
    if os.environ.get("FIR_FLASHVM_RUNNER"):
        a.write_bytes(object("alpha", trace("first")))
        b.write_bytes(object("beta", trace("second")))
        call("link", out, a, b)
        run = subprocess.run(
            [os.environ["FIR_FLASHVM_RUNNER"], str(out)], capture_output=True, check=True
        )
        if not (run.stdout == b"first\nsecond\n"):
            raise AssertionError("condition check failed: linker/tests/check.py:115")
    # The object profile admits AVM1 Divide used by FIR f64.div.
    divide = (
        b"\x96\x05\0\x07"
        + struct.pack("<i", 6)
        + b"\x96\x05\0\x07"
        + struct.pack("<i", 2)
        + b"\x0d\x26\0"
    )
    a.write_bytes(object("divide", divide))
    call("link", out, a)
    if os.environ.get("FIR_FLASHVM_RUNNER"):
        run = subprocess.run(
            [os.environ["FIR_FLASHVM_RUNNER"], str(out)], capture_output=True, check=True
        )
        if not (run.stdout == b"3\n"):
            raise AssertionError("condition check failed: linker/tests/check.py:130")
print(f"{checks} linker subprocess checks")


# Resource imports are checked independently of the linker bit writer.
class Bits:
    def __init__(self, data, bit=0):
        self.data, self.bit = data, bit

    def read(self, n):
        result = 0
        for _ in range(n):
            result = (result << 1) | ((self.data[self.bit // 8] >> (7 - self.bit % 8)) & 1)
            self.bit += 1
        return result

    def signed(self, n):
        v = self.read(n)
        return v - (1 << n) if n and v >> (n - 1) else v

    def align(self):
        self.bit = (self.bit + 7) // 8 * 8


def rect(data, offset):
    b = Bits(data, offset * 8)
    n = b.read(5)
    coords = [b.signed(n) for _ in range(4)]
    b.align()
    return coords, b.bit // 8


with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    out = p / "scene.swf"
    svg = p / "shape.svg"
    wav = p / "tone.wav"
    root = Path(__file__).resolve().parents[1] / "examples"
    subprocess.run([sys.executable, root / "build-assets.py", p], check=True)

    call(
        "link",
        out,
        "--svg",
        "panel",
        root / "panel.svg",
        "--jpeg",
        "tile",
        p / "tile.jpg",
        "--wav",
        "tone",
        p / "tone.wav",
        "--place",
        "panel",
        "20",
        "30",
        "1",
        "--place",
        "tile",
        "150",
        "30",
        "2",
        "--play",
        "tone",
    )
    records = tags(out.read_bytes())
    ids = []
    if not ([tag for tag, _ in records] == [32, 21, 32, 14, 56, 26, 26, 15, 1, 0]):
        raise AssertionError("condition check failed: linker/tests/check.py:195")
    # Independent edge decoding confirms rectangle dimensions and style indices.
    body = records[0][1]
    ids.append(struct.unpack_from("<H", body)[0])
    bounds, pos = rect(body, 2)
    if not (bounds == [0, 2400, 0, 1600]):
        raise AssertionError("condition check failed: linker/tests/check.py:200")
    if not (body[pos : pos + 8] == b"\x01\x00 \xa0`\xff\x00\x10"):
        raise AssertionError("condition check failed: linker/tests/check.py:201")
    b = Bits(body, (pos + 8) * 8)
    if not (b.read(1) == 0 and b.read(5) == 5):
        raise AssertionError("condition check failed: linker/tests/check.py:203")
    n = b.read(5)
    if not ([b.signed(n), b.signed(n)] == [0, 0] and b.read(1) == 1):
        raise AssertionError("condition check failed: linker/tests/check.py:205")
    edges = []
    for _ in range(4):
        if not (b.read(1) == 1 and b.read(1) == 1):
            raise AssertionError("condition check failed: linker/tests/check.py:208")
        n = b.read(4) + 2
        if not (b.read(1) == 0):
            raise AssertionError("condition check failed: linker/tests/check.py:210")
        vertical = b.read(1)
        delta = b.signed(n)
        edges.append((vertical, delta))
    if not (edges == [(0, 2400), (1, 1600), (0, -2400), (1, -1600)] and b.read(6) == 0):
        raise AssertionError("condition check failed: linker/tests/check.py:214")
    # JPEG is preserved byte-for-byte; its generated display shape has another ID.
    if not (records[1][1][2:] == (p / "tile.jpg").read_bytes()):
        raise AssertionError("condition check failed: linker/tests/check.py:216")
    if not (
        struct.unpack_from("<H", records[2][1])[0] != struct.unpack_from("<H", records[1][1])[0]
    ):
        raise AssertionError("condition check failed: linker/tests/check.py:217")
    image = records[2][1]
    bounds, pos = rect(image, 2)
    if not (bounds == [0, 160, 0, 160] and image[pos : pos + 2] == b"\x01A"):
        raise AssertionError("condition check failed: linker/tests/check.py:220")
    if not (
        struct.unpack_from("<H", image, pos + 2)[0] == struct.unpack_from("<H", records[1][1])[0]
    ):
        raise AssertionError("condition check failed: linker/tests/check.py:221")
    matrix = Bits(image, (pos + 4) * 8)
    if not (matrix.read(1) == 1):
        raise AssertionError("condition check failed: linker/tests/check.py:223")
    n = matrix.read(5)
    if not ([matrix.signed(n), matrix.signed(n)] == [20 << 16, 20 << 16] and matrix.read(1) == 0):
        raise AssertionError("condition check failed: linker/tests/check.py:225")
    n = matrix.read(5)
    if not ([matrix.signed(n), matrix.signed(n)] == [0, 0]):
        raise AssertionError("condition check failed: linker/tests/check.py:227")
    import wave

    with wave.open(str(p / "tone.wav"), "rb") as f:
        samples = f.readframes(f.getnframes())
        count = f.getnframes()
    sound = records[3][1]
    if not (
        sound[2] == 54 and struct.unpack_from("<I", sound, 3)[0] == count and (sound[7:] == samples)
    ):
        raise AssertionError("condition check failed: linker/tests/check.py:234")
    # ExportAssets includes every named input; placement and StartSound IDs resolve.
    exports = records[4][1]
    if not (struct.unpack_from("<H", exports)[0] == 3):
        raise AssertionError("condition check failed: linker/tests/check.py:239")
    cursor = 2
    symbols = {}
    while cursor < len(exports):
        identifier = struct.unpack_from("<H", exports, cursor)[0]
        cursor += 2
        end = exports.index(0, cursor)
        symbols[exports[cursor:end].decode()] = identifier
        cursor = end + 1
    if not (set(symbols) == {"panel", "tile", "tone"} and len(set(symbols.values())) == 3):
        raise AssertionError("condition check failed: linker/tests/check.py:248")
    for index, name, x, y, depth in [(5, "panel", 400, 600, 1), (6, "tile", 3000, 600, 2)]:
        body = records[index][1]
        if not (body[0] == 6):
            raise AssertionError("condition check failed: linker/tests/check.py:251")
        if not (struct.unpack_from("<HH", body, 1) == (depth, symbols[name])):
            raise AssertionError("condition check failed: linker/tests/check.py:252")
        b = Bits(body, 40)
        if not (b.read(1) == 0 and b.read(1) == 0):
            raise AssertionError("condition check failed: linker/tests/check.py:254")
        n = b.read(5)
        if not ([b.signed(n), b.signed(n)] == [x, y]):
            raise AssertionError("condition check failed: linker/tests/check.py:256")
    if not (records[7][1] == struct.pack("<HB", symbols["tone"], 0)):
        raise AssertionError("condition check failed: linker/tests/check.py:257")
    if os.environ.get("FIR_FLASHVM_RUNNER"):
        subprocess.run(
            [os.environ["FIR_FLASHVM_RUNNER"], str(out)], check=True, capture_output=True
        )
    panel = (root / "panel.svg").read_text()
    for bad in [
        "",
        panel.replace("www.w3.org", "example.invalid"),
        panel.replace('width="120"', 'width="-1"'),
        panel.replace('width="120"', 'width="' + "9" * 150 + '"'),
        panel.replace('width="120"', 'width="0"'),
        panel.replace('width="120"', 'width="120" width="120"'),
        panel.replace('<rect width="120"', '<rect width="119"'),
        panel.replace('fill="#20a060"', 'fill="url(#gradient)"'),
        panel.replace('fill="#20a060"', 'fill-opacity="1.5"'),
        panel.replace("<rect ", '<rect transform="translate(1 2)" '),
        panel.replace("<rect ", '<rect x="1" '),
        panel.replace("</svg>", "<path d='M0 0h2'/></svg>"),
        panel + "<svg/>",
        panel.replace("</svg>", "<!-- unclosed</svg>"),
        panel.replace("</svg>", "<!-- bad\x01character --></svg>"),
        "<!DOCTYPE svg>" + panel,
    ]:
        svg.write_text(bad, encoding="utf-8")
        out.write_bytes(b"keep")
        call("link", out, "--svg", "shape", svg, good=False)
        if not (out.read_bytes() == b"keep"):
            raise AssertionError("rejected SVG changed the existing output")
    svg.write_bytes(b"<!--\xc0\xae-->" + panel.encode("utf-8"))
    call("link", out, "--svg", "shape", svg, good=False)
    svg.write_text(
        "\ufeff<?xml version='1.0' encoding='UTF-8'?><!-- панель -->"
        "<svg width='2px' height='1' xmlns='http://www.w3.org/2000/svg'>"
        "<rect x='0px' y='0' height='1px' width='2' fill-opacity='.5' fill='#c5A'></rect></svg>",
        encoding="utf-8",
    )
    call("link", out, "--svg", "shape", svg)
    _, shape = tags(out.read_bytes())[0]
    bounds, pos = rect(shape, 2)
    if bounds != [0, 40, 0, 20] or shape[pos:pos + 6] != b"\x01\x00\xcc\x55\xaa\x80":
        raise AssertionError("SVG size, fill, or alpha differs in DefineShape3")
    for kind, source in [("jpeg", p / "tile.jpg"), ("wav", p / "tone.wav")]:
        data = source.read_bytes()
        for cut in [0, 1, 4, 12, len(data) // 2, len(data) - 1]:
            wav.write_bytes(data[:cut])
            out.write_bytes(b"keep")
            call("link", out, "--" + kind, "asset", wav, good=False)
            if not (out.read_bytes() == b"keep"):
                raise AssertionError("condition check failed: linker/tests/check.py:281")
    for rate_code, rate in enumerate((5512, 11025, 22050, 44100)):
        for channels in (1, 2):
            for sample_bytes in (1, 2):
                pcm = bytes([128 if sample_bytes == 1 else 0]) * 8 * channels * sample_bytes
                with wave.open(str(wav), "wb") as f:
                    f.setparams((channels, sample_bytes, rate, 0, "NONE", "not compressed"))
                    f.writeframes(pcm)
                call("link", out, "--wav", "sound", wav)
                body = next(body for tag, body in tags(out.read_bytes()) if tag == 14)
                if not (
                    body[2] == 48 | rate_code << 2 | (2 if sample_bytes == 2 else 0) | channels - 1
                ):
                    raise AssertionError("condition check failed: linker/tests/check.py:291")
                if not (struct.unpack_from("<I", body, 3)[0] == 8 and body[7:] == pcm):
                    raise AssertionError("condition check failed: linker/tests/check.py:294")
    out.write_bytes(b"keep")
    call(
        "link",
        out,
        "--svg",
        "panel",
        root / "panel.svg",
        "--place",
        "missing",
        "0",
        "0",
        "1",
        good=False,
    )
    if not (out.read_bytes() == b"keep"):
        raise AssertionError("condition check failed: linker/tests/check.py:309")
print(f"{checks} total linker/resource subprocess checks")

# Inspection uses the same validating core; no output is published on bad input.
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    a, b, lib = p / "a.swo", p / "b.swo", p / "library.swa"
    a.write_bytes(object("alpha", b"\0"))
    b.write_bytes(object("beta", trace("extension"), 1))
    if not (call("inspect", a).stdout == b"module alpha code 1 requirements 0\n"):
        raise AssertionError("condition check failed: linker/tests/check.py:318")
    call("archive", lib, a, b)
    expected = (
        b"module alpha code 1 requirements 0\n"
        + f'module beta code {len(trace("extension"))} requirements 1\n'.encode()
    )
    if not (call("inspect", lib).stdout == expected):
        raise AssertionError("condition check failed: linker/tests/check.py:324")
    data = lib.read_bytes()
    for cut in range(len(data)):
        lib.write_bytes(data[:cut])
        if not (call("inspect", lib, good=False).stdout == b""):
            raise AssertionError("condition check failed: linker/tests/check.py:328")
    lib.write_bytes(data + b"extra")
    if not (call("inspect", lib, good=False).stdout == b""):
        raise AssertionError("condition check failed: linker/tests/check.py:330")
    lib.write_bytes(data[:-1] + b"\1")
    if not (call("inspect", lib, good=False).stdout == b""):
        raise AssertionError("condition check failed: linker/tests/check.py:332")
    if not (call("inspect", p / "missing", good=False).stdout == b""):
        raise AssertionError("condition check failed: linker/tests/check.py:333")
    for args in [("inspect",), ("inspect", a, b)]:
        result = subprocess.run([EXE, *map(str, args)], capture_output=True, timeout=15)
        if not (result.returncode == 2 and result.stdout == b""):
            raise AssertionError("condition check failed: linker/tests/check.py:336")
# Keep the independent opcode fixture in its own live temporary directory.
with tempfile.TemporaryDirectory() as bits_directory:
    bit_root = Path(bits_directory)
    bit_object = bit_root / "bits.swo"
    bit_movie = bit_root / "bits.swf"
    payload = b"\x07" + struct.pack("<i", -1) + b"\x07" + struct.pack("<i", 42)
    code = b"\x96" + struct.pack("<H", len(payload)) + payload + b"\x62\x26\0"
    bit_object.write_bytes(object("signed_bits", code))
    call("link", bit_movie, bit_object)
    if [body for tag, body in tags(bit_movie.read_bytes()) if tag == 12] != [code]:
        raise RuntimeError("linker changed or rejected standard AVM1 BitXor")
# Standard Not must preserve normalized bool actions exactly through independent linking.
with tempfile.TemporaryDirectory() as boolean_directory:
    boolean_root = Path(boolean_directory)
    boolean_object = boolean_root / "bool.swo"
    boolean_movie = boolean_root / "bool.swf"
    code = b"\x96\x02\x00\x05\x01\x12\x26\x00"
    boolean_object.write_bytes(object("boolean_not", code))
    call("link", boolean_movie, boolean_object)
    if [body for tag, body in tags(boolean_movie.read_bytes()) if tag == 12] != [code]:
        raise RuntimeError("linker changed or rejected standard AVM1 Not")
# Ordered IEEE equality uses ordinary bool And; preserve its exact action sequence.
with tempfile.TemporaryDirectory() as ordered_directory:
    ordered_root = Path(ordered_directory)
    ordered_object = ordered_root / "ordered.swo"
    ordered_movie = ordered_root / "ordered.swf"
    code = b"\x96\x04\x00\x05\x01\x05\x00\x10\x26\x00"
    ordered_object.write_bytes(object("ordered_and", code))
    call("link", ordered_movie, ordered_object)
    if [body for tag, body in tags(ordered_movie.read_bytes()) if tag == 12] != [code]:
        raise RuntimeError("linker changed or rejected standard AVM1 And")
print(f"{checks} total checks including inspection")

# Stage options affect real SWF header fields, independent of the bit writer.
with tempfile.TemporaryDirectory() as tmp:
    p = Path(tmp)
    a = p / "a.swo"
    out = p / "scene.swf"
    a.write_bytes(object("stage", b"\0"))
    for width, height, fps in [(1, 1, 1), (3276, 3276, 255), (640, 480, 30)]:
        call("link", out, a, "--size", width, height, "--fps", fps)
        data = decode_cws(out.read_bytes())
        bounds, pos = rect(data, 8)
        if not (bounds == [0, width * 20, 0, height * 20]):
            raise AssertionError("condition check failed: linker/tests/check.py:349")
        if not (struct.unpack_from("<HH", data, pos) == (fps << 8, 1)):
            raise AssertionError("condition check failed: linker/tests/check.py:350")
    for option in [
        ("--size", "0", "1"),
        ("--size", "3277", "1"),
        ("--size", "1", "-2"),
        ("--size", "1"),
        ("--fps", "0"),
        ("--fps", "256"),
        ("--fps", "1x"),
        ("--fps", "9" * 200),
        ("--fps", ""),
        ("--fps",),
    ]:
        out.write_bytes(b"preserve")
        result = subprocess.run(
            [EXE, "link", str(out), str(a), *option], capture_output=True, timeout=15
        )
        if not (result.returncode == 2 and out.read_bytes() == b"preserve"):
            raise AssertionError("condition check failed: linker/tests/check.py:367")
    # A resource operand is data, never permission to emit extension code.
    a.write_bytes(object("channels", b"\0", 1))
    out.write_bytes(b"preserve")
    root = Path(__file__).resolve().parents[1] / "examples"
    (p / "--extensions").write_bytes((root / "panel.svg").read_bytes())
    for explicit, expected_status in [(False, 1), (True, 0)]:
        args = [EXE, "link", str(out), str(a), "--svg", "panel", "--extensions"]
        if explicit:
            args.append("--extensions")
        result = subprocess.run(args, cwd=p, capture_output=True, timeout=15)
        if not (result.returncode == expected_status):
            raise AssertionError(result.stderr)
        if not explicit:
            if not (b"enable extensions explicitly" in result.stderr):
                raise AssertionError("condition check failed: linker/tests/check.py:380")
            if not (out.read_bytes() == b"preserve"):
                raise AssertionError("condition check failed: linker/tests/check.py:381")
        else:
            tags(out.read_bytes())
    # Modulo is a one-byte standard action, preserved through object/archive
    # linking. It adds no extension requirement and does not relax framing.
    modulo = b"\x96\x05\x00\x07" + struct.pack("<i", -7)
    modulo += b"\x96\x05\x00\x07" + struct.pack("<i", 3) + b"\x3f\x26\x00"
    a.write_bytes(object("remainder", modulo))
    call("link", out, a)
    if [body for tag, body in tags(out.read_bytes()) if tag == 12] != [modulo]:
        raise RuntimeError("Modulo action bytes changed during linking")
    remainder_lib = a.parent / "remainder-only.swa"
    call("archive", remainder_lib, a)
    call("link", out, remainder_lib)
    if [body for tag, body in tags(out.read_bytes()) if tag == 12] != [modulo]:
        raise RuntimeError("Modulo action bytes changed in archive linking")
    for invalid in (modulo[:-1], modulo + b"\x00", b"\x3e\x00"):
        a.write_bytes(object("remainder", invalid))
        out.write_bytes(b"preserve")
        call("link", out, a, good=False)
        if out.read_bytes() != b"preserve":
            raise RuntimeError("Modulo framing rejection changed existing output")

    # EN: The IDE needs a large archive. Verify action order and the combined input limit.
    # RU: IDE нужен большой архив. Проверить порядок действий и общий лимит входов.
    actions = [trace(f"article {index}") for index in range(4096)]
    members = [object(f"article_{index}", body) for index, body in enumerate(actions)]
    books = p / "reference.swa"
    records = b"".join(struct.pack("<I", len(member)) + member for member in members)
    books.write_bytes(b"SWA1" + struct.pack("<II", 1, len(members)) + records)
    call("link", out, books)
    linked = out.read_bytes()
    if [body for tag, body in tags(linked) if tag == 12] != actions:
        raise RuntimeError("Large reference archive linked out of order")
    a.write_bytes(object("another_article", b"\x00"))
    failure = call("link", out, books, a, good=False)
    if b"link input limit exceeded" not in failure.stderr or out.read_bytes() != linked:
        raise RuntimeError("Too many code objects changed existing output")
print(f"{checks} total checks including stage policy")
