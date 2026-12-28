#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
"""Generate independent raw LZMA1 and zlib streams; nothing is stored in Git.
Создать независимые потоки LZMA1 и zlib; в Git ничего не сохраняется.
"""
import argparse
import lzma
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[5] / "tools" / "native-as3"))
from movie import build, stage


def zws(fws, dictionary=65536, lc=3, lp=0, pb=2):
    """Return a ZWS for fws using the given LZMA dictionary bytes, lc, lp, pb.
    Вернуть ZWS для fws с заданными байтами словаря LZMA, lc, lp, pb.
    The Python encoder emits an end marker. / Кодировщик Python пишет маркер.
    """
    body = lzma.compress(fws[8:], format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    props = struct.pack("<BI", (pb * 5 + lp) * 9 + lc, dictionary)
    return b"Z" + fws[1:8] + struct.pack("<I", len(body)) + props + body



def markerless_zws(fws, tool, directory, dictionary, lc, lp, pb):
    """Return a ZWS with no end marker using the independent native encoder.
    fws is borrowed, directory owns scratch files, tool is the helper executable;
    dictionary is in bytes, lc/lp/pb are LZMA properties. Propagate tool errors.
    Вернуть ZWS без маркера независимым кодировщиком tool. fws заимствован,
    directory владеет временными файлами; dictionary в байтах, lc/lp/pb —
    свойства LZMA. Ошибки кодировщика передаются вызывающему коду.
    """
    source = directory / "markerless-body.raw"
    output = directory / "markerless-stream.raw"
    source.write_bytes(fws[8:])
    subprocess.run([str(tool.resolve()), str(source), str(output),
                    str(dictionary), str(lc), str(lp), str(pb)],
                   check=True, timeout=30)
    body = output.read_bytes()
    if not body:
        raise ValueError("Empty markerless raw stream")
    props = struct.pack("<BI", (pb * 5 + lp) * 9 + lc, dictionary)
    return b"Z" + fws[1:8] + struct.pack("<I", len(body)) + props + body


def replace(data, offset, value):
    """Replace len(value) bytes of data at offset; return new bytes.
    Заменить len(value) байтов data со смещения offset; вернуть новые байты.
    """
    return data[:offset] + value + data[offset + len(value):]


def single_abc(fws):
    """Extract the sole ABC block for direct packaging. / Извлечь единственный блок ABC для упаковки."""
    cursor = 12 + (5 + 4 * (fws[8] >> 3) + 7) // 8
    abc = None
    while cursor + 2 <= len(fws):
        header, = struct.unpack_from("<H", fws, cursor)
        cursor += 2
        code, size = header >> 6, header & 63
        if size == 63:
            size, = struct.unpack_from("<I", fws, cursor)
            cursor += 4
        end = cursor + size
        if end > len(fws):
            raise ValueError("truncated SWF tag")
        if code == 82:
            name_end = fws.find(b"\0", cursor + 4, end)
            if abc is not None or not cursor + 4 <= name_end < end - 1:
                raise ValueError("expected one complete DoABC block")
            abc = fws[name_end + 1:end]
        cursor = end
        if code == 0:
            break
    if not abc:
        raise ValueError("missing DoABC block")
    return abc


def verify_packager(tool, runner, abc, document, directory, scene=None):
    """Run all three directly authored containers in both VM engines.
    Исполнить все три напрямую собранных контейнера в обоих движках.
    """
    base = [str(tool.resolve()), "abc"]
    options = ["--swf-version", "13", "--document-class", document]
    prefix = "linked"
    runner_options = []
    if scene:
        options += ["--scene", str(scene.resolve())]
        prefix += "-scene"
        runner_options.append("--scene")
    else:
        options += ["--size", "320", "240", "--fps", "12"]
    images = []
    for name, encoding in (("fws", ["--uncompressed"]), ("cws", []), ("zws", ["--zws"])):
        path = directory / (prefix + "-" + name + ".swf")
        subprocess.run(base + [str(path), str(abc)] + options + encoding,
                       check=True, timeout=30)
        images.append(path)
    # EN: SWL's valid RECT width can differ from the independent wrapper.
    # Its own FWS is therefore the reference for metadata and exact body.
    # RU: Допустимая ширина RECT у SWL может отличаться. Эталон — его FWS.
    fws, cws, compressed = (path.read_bytes() for path in images)
    assert cws[:8] == b"C" + fws[1:8] and zlib.decompress(cws[8:]) == fws[8:]
    assert compressed[:8] == b"Z" + fws[1:8]
    # EN: Independently decode the SDK output, including its end marker.
    # RU: Независимо распаковать результат SDK, включая конечный маркер.
    assert struct.unpack_from("<I", compressed, 8)[0] == len(compressed) - 17
    encoded, dictionary = struct.unpack_from("<BI", compressed, 12)
    pb, hist = divmod(encoded, 45)
    lp, lc = divmod(hist, 9)
    decoder = lzma.LZMADecompressor(format=lzma.FORMAT_RAW, filters=[{
        "id": lzma.FILTER_LZMA1, "dict_size": dictionary, "lc": lc, "lp": lp, "pb": pb
    }])
    assert decoder.decompress(compressed[17:]) == fws[8:]
    assert decoder.eof and not decoder.unused_data
    malformed = directory / "linked-short.swf"
    malformed.write_bytes(compressed[:16])
    huge = directory / "linked-huge.swf"
    huge.write_bytes(replace(compressed, 4, struct.pack("<I", 0x7fffffff)))
    future = directory / "linked-future.swf"
    future.write_bytes(replace(compressed, 3, b"\x12"))
    subprocess.run([str(runner)] + runner_options + ["3", "1"] + [str(path) for path in images] +
                   [str(malformed), str(huge), str(future)], check=True, timeout=90)
    if scene:
        print("PASS SWL authored two-frame SWLP1 SWF13 FWS/CWS/ZWS", flush=True)
    else:
        print("PASS SWL directly authored SWF13 FWS/CWS/ZWS", flush=True)


def main():
    """Compile the supplied AS source twice and run the corpus.
    CLI errors or failing subprocesses result in nonzero exit; temp files go away.
    Дважды собрать указанный AS исходник и запустить корпус.
    Ошибка CLI или дочернего процесса даёт ненулевой выход; временные файлы удаляются.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--runner", type=Path, required=True)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--encoder", type=Path, help="Optional SWL ZWS writer to verify")
    parser.add_argument("--packager", type=Path, help="Optional SWL explicit-version ABC packager")
    parser.add_argument("--scene-packager", type=Path, help="Two-frame SWLP1 plan (requires --packager)")
    parser.add_argument("--markerless-encoder", type=Path,
                        help="Optional liblzma >= 5.4 markerless oracle helper")
    parser.add_argument("source", type=Path)
    args = parser.parse_args()
    if args.scene_packager and not args.packager:
        parser.error("--scene-packager requires --packager")
    with tempfile.TemporaryDirectory(prefix="flashvm-zws-") as work:
        directory = Path(work)
        for optimized in (False, True):
            compiled = directory / "compiled.swf"
            build(args.compiler, compiled, args.source, 13, optimized)
            fws = stage(compiled.read_bytes(), 320, 240, 12)
            cws = b"C" + fws[1:8] + zlib.compress(fws[8:])
            compressed = zws(fws)
            # EN: Alter every boundary before a valid movie is loaded again.
            # RU: Изменить каждую границу перед повторной загрузкой фильма.
            n = len(compressed) - 17
            invalid = {
                "old": replace(compressed, 3, b"\x0c"),
                "short": compressed[:16],
                "size": replace(compressed, 8, struct.pack("<I", n - 1)),
                "props": replace(compressed, 12, b"\xff"),
                "truncate": replace(compressed[:-1], 8, struct.pack("<I", n - 1)),
                "trailing": replace(compressed + b"\0", 8, struct.pack("<I", n + 1)),
                "out-short": replace(compressed, 4, struct.pack("<I", len(fws) - 1)),
                "out-long": replace(compressed, 4, struct.pack("<I", len(fws) + 1)),
                "range-init": replace(compressed, 17, b"\xff"),
                "invalid-tag": zws(replace(fws, len(fws) - 2, b"\x01\0")),
            }
            valid = [fws, cws, compressed, zws(fws, 4096, 0, 0, 0),
                     zws(fws, 1048576, 2, 1, 4),
                     replace(compressed, 13, b"\xff\xff\xff\xff")]
            if args.markerless_encoder:
                for properties in ((65536, 3, 0, 2), (1048576, 2, 1, 4)):
                    markerless = markerless_zws(fws, args.markerless_encoder,
                                                directory, *properties)
                    valid.append(markerless)
                    # EN: Keep the counted size correct but corrupt the range stream.
                    # RU: Сохранить верный размер, но испортить диапазонный поток.
                    suffix = str(properties[0])
                    invalid["markerless-trailing-" + suffix] = replace(
                        markerless + b"\0", 8,
                        struct.pack("<I", len(markerless) - 16))
                    invalid["markerless-truncated-" + suffix] = replace(
                        markerless[:-1], 8,
                        struct.pack("<I", len(markerless) - 18))
                print("Independent no-end-marker cases: 2 valid, 4 invalid", flush=True)
            else:
                print("Independent no-end-marker cases not run (helper not configured)",
                      flush=True)
            if args.encoder:
                original = directory / "linker-input.fws"
                encoded = directory / "linker-output.swf"
                original.write_bytes(fws)
                subprocess.run([str(args.encoder.resolve()), "zws", str(encoded), str(original)],
                               check=True, timeout=30)
                valid.append(encoded.read_bytes())
            # EN: Huge advertised dictionary must not allocate a huge buffer.
            # RU: Огромный объявленный словарь не должен выделить огромный буфер.
            paths = []
            for name, data in [("valid-%d" % i, x) for i, x in enumerate(valid)] + list(invalid.items()):
                path = directory / (name + ".swf")
                path.write_bytes(data)
                paths.append(str(path))
            huge = directory / "huge.swf"
            huge.write_bytes(replace(compressed, 4, struct.pack("<I", 0x7fffffff)))
            future = directory / "future.swf"
            future.write_bytes(replace(compressed, 3, b"\x12"))
            subprocess.run([str(args.runner), str(len(valid)), str(len(invalid))] +
                           paths + [str(huge), str(future)], check=True, timeout=90)
            print("PASS independent SWF13 ZWS native AS3 optimize=%s" % optimized, flush=True)
            if args.packager:
                abc = directory / "compiled.abc"
                abc.write_bytes(single_abc(fws))
                verify_packager(args.packager, args.runner, abc, args.source.stem, directory)
                if args.scene_packager:
                    verify_packager(args.packager, args.runner, abc, args.source.stem,
                                    directory, args.scene_packager)


if __name__ == "__main__":
    main()
