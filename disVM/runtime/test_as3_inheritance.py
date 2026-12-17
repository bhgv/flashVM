# Copyright (c) 2026 bhgv
# EN: Verify the native IDE worker's inherited AS3 project and relocated SWC symbols.
# RU: Проверить наследование AS3 и перенумерацию SWC в штатном потоке сборки.
import argparse
import os
from pathlib import Path
import shutil
import struct
import subprocess
import zlib
from zipfile import ZipFile


# EN: Read the root SWF records from the counted, compressed project image.
# RU: Прочитать корневые теги из сжатого образа проекта.
def tags(path):
    movie = path.read_bytes()
    if movie[:4] != b"CWS\x09":
        raise RuntimeError(f"expected SWF 9 in {path.name}")
    body = zlib.decompress(movie[8:])
    offset = (5 + 4 * (body[0] >> 3) + 7) // 8 + 4
    while offset < len(body):
        header, = struct.unpack_from("<H", body, offset)
        offset += 2
        code = header >> 6
        length = header & 63
        if length == 63:
            length, = struct.unpack_from("<I", body, offset)
            offset += 4
        yield code, body[offset:offset + length]
        offset += length


# EN: Assert that art bindings use IDs distinct from the original authoring plan.
# RU: Проверить, что привязки ресурсов используют ID вне авторского плана.
def check_symbols(movie):
    targets = {}
    sprites = set()
    morphs = {}
    buttons = set()
    for code, payload in tags(movie):
        if code == 39:
            sprites.add(struct.unpack_from("<H", payload)[0])
        elif code == 34:
            buttons.add(struct.unpack_from("<H", payload)[0])
        elif code in (46, 84):
            morphs[code] = struct.unpack_from("<H", payload)[0]
        elif code == 76:
            count, = struct.unpack_from("<H", payload)
            at = 2
            for _ in range(count):
                ident, = struct.unpack_from("<H", payload, at)
                end = payload.index(0, at + 2)
                targets[payload[at + 2:end]] = ident
                at = end + 1
    tile = targets.get(b"art.Panel_Tile")
    if tile is None or tile in (0, 1, 2) or tile not in sprites or 2 not in sprites:
        raise RuntimeError("linked Flex sprite collides with authored character IDs")
    if morphs.keys() != {46, 84} or len({tile, *morphs.values()} - {0, 1, 2}) != 3:
        raise RuntimeError("linked morph definitions lost distinct IDs")
    if len(buttons) != 1 or buttons & {0, 1, 2, tile, *morphs.values()}:
        raise RuntimeError("linked button definition lost its own ID")


# EN: Play the exact built movies and check the trace from their embedded resources.
# RU: Воспроизвести результаты сборки и проверить трассу встроенных ресурсов.
def check_playback(player, directory):
    films = [
        ("Discovered", "6\n"),
        ("Discovered-debug", "6\n"),
        ("Discovered-edited", "10\n"),
        ("Constructors", "71\n"),
        ("Constructors-debug", "71\n"),
        ("Inherited", "22\n1\n"),
        ("Inherited-debug", "22\n1\n"),
        ("Inherited-labeled", "22\n2\n53\n"),
        ("Inherited-eager", "2\n"),
    ]
    if (directory / "BinaryDocument.swf").is_file():
        expected = "8\n41\n21\n11\n31\n10\n15\n14\n"
        films.extend((("BinaryDocument", expected), ("BinaryDocument-debug", expected)))
    if (directory / "MixedBase.swf").is_file():
        films.extend((("MixedBase", "10\n"), ("MixedBase-debug", "10\n")))
    notice = '[NativeNotice type="demo" count=23]\n'
    event_trace = notice + (notice + "false\n") * 2 + "true\nfalse\ntrue\nfalse\ntrue\n"
    event_trace += notice + "9\n20\ntick\ntrue\nredraw\ntrue\n13\nnull\n"
    event_trace += "27\n14\n28\ntrue\nfalse\n"
    for title, expected in (("EventDocument", event_trace),
                            ("TextDocument", "textInput\nmessage\nbad\nasync\nio!\nchanged!\nsecurity\nvalue\nime\ntrue\n"),
                            ("PayloadDocument", "true\n201\ninfo\nnull\nnull\nnull\nnull\n"),
                            ("TextMetricsDocument",
                             "true\ntrue\ninput\nleft\ncenter\nbold\ndevice\n9\n6\n18\nblock\ncenter\n"),
                            ("GeometryDocument", "55\n20\ntrue\ntrue\n1\n7\n24\n47\n28\n65\n55\n"
                             "true\ntrue\n0\ntrue\n0\n1\ntrue\ntrue\n0\nfalse\n50\ntrue\nstage queued\nrender\ntrue\n")):
        films.extend(((title, expected), (title + "-debug", expected)))
    arguments = [player]
    for name, trace in films:
        expected = directory / (name + ".trace")
        expected.write_text(trace, encoding="ascii")
        arguments.extend((expected, directory / (name + ".swf")))
    subprocess.run(arguments, check=True, timeout=30)


# EN: Use a new directory so results cannot come from an older test run.
# RU: Использовать новый каталог, чтобы исключить старые результаты.
def main():
    parser = argparse.ArgumentParser()
    for name in ("runtime", "sources", "price", "art", "cells", "output"):
        parser.add_argument(name, type=lambda path: Path(path).resolve())
    parser.add_argument("--no-jit", action="store_true")
    parser.add_argument("--rules", type=lambda path: Path(path).resolve(), help="RuleScore.swc beside Tile.swc by default")
    parser.add_argument("--binary-bases", type=lambda path: Path(path).resolve(), help="Directory with the two Flex bases")
    parser.add_argument("--playback", type=lambda path: Path(path).resolve())
    parser.add_argument("--debugger", type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    args.output.mkdir()
    discovered = {
        "/source-tree/demo/Discovered.as3": args.sources / "discovery/Discovered.as3",
        "/source-tree/origin/DiscoveredBase.as3": args.sources / "discovery/DiscoveredBase.as3",
        "/source-tree/related/measure.as": args.sources / "discovery/measure.as",
    }
    mount = args.output / "source-tree.zip"
    mixed_source = args.sources / "swc-bases/mixed/AuthorBase.as"
    mixed_library = args.binary_bases / "SourceBacked.swc" if args.binary_bases else None
    with ZipFile(mount, "w") as archive:
        for path, source in discovered.items():
            archive.write(source, Path(path).relative_to("/source-tree").as_posix())
        if mixed_library and mixed_library.is_file():
            archive.write(mixed_source, "mixed/AuthorBase.as")
            shutil.copyfile(mixed_library, args.output / mixed_library.name)
    shutil.copyfile(args.sources / "discovery/Discovered.as3", args.output / "Discovered.as3")
    paths = {
        "/project/InheritedDocument.as3": args.sources / "inheritance/InheritedDocument.as3",
        "/project/scene/ScenePrices.as3": args.sources / "inheritance/ScenePrices.as3",
        "/project/scene/SceneBase.as3": args.sources / "inheritance/SceneBase.as3",
        "/project/shop/Quote.as3": args.sources / "swc/SwcQuote.as3",
    }
    projects = {
        "TextMetricsDocument": (),
        "GeometryDocument": ("GeometryRoot",),
        "EventDocument": ("Notice", "Progress", "Timer", "Focus", "Mouse", "Keyboard", "Relay", "MouseChild"),
        "TextDocument": ("Text", "Error", "AsyncError", "IOError", "SecurityError", "Data", "IME", "FullScreen"),
        "PayloadDocument": ("Activity", "HTTPStatus", "Status", "ContextMenu", "NetFilter", "NetStatus", "Sync"),
    }
    events = {}
    for title, names in projects.items():
        events[f"/project/{title}.as3"] = args.sources / "inheritance" / f"{title}.as3"
        for name in names:
            events[f"/project/demo/Native{name}.as3"] = args.sources / "inheritance" / f"Native{name}.as3"
    for source in (*paths.values(), *events.values(), args.sources / "StatefulDocument.swlp",
                   args.sources / "inheritance/Score.as3", args.sources / "inheritance/RuleBase.as3",
                   args.sources / "inheritance/IReading.as3", args.sources / "inheritance/IScore.as3",
                   args.sources / "inheritance/ICellRunner.as3",
                   args.sources / "inheritance/NativeCellBase.as3", args.sources / "inheritance/NativeCellEntry.as3"):
        shutil.copyfile(source, args.output / source.name)
    shutil.copyfile(args.price, args.output / "StatefulLibrary.swc")
    shutil.copyfile(args.art, args.output / "Tile.swc")
    shutil.copyfile(args.rules or args.art.with_name("RuleScore.swc"), args.output / "RuleScore.swc")
    shutil.copyfile(args.cells, args.output / "StaticCell.swc")
    if args.binary_bases:
        for name in ("BinaryRoot.swc", "BinaryBase.swc"):
            shutil.copyfile(args.binary_bases / name, args.output / name)
        shutil.copyfile(args.sources / "inheritance/BinaryDocument.as3", args.output / "BinaryDocument.as3")
    command = [str(args.runtime), "--mount-archive", str(mount), "/source-tree",
               "--native-spawn", "--no-jit" if args.no_jit else "--jit",
               str(args.runtime.parent / "as3-inheritance.dis")]
    result = subprocess.run(command, cwd=args.output, text=True, capture_output=True, timeout=60,
                            env=dict(os.environ, TMPDIR=str(args.output / "unavailable")))
    if result.returncode or "PASS native AS3 inheritance and SWC resources" not in result.stdout:
        raise RuntimeError(result.stdout + result.stderr)
    discovery_index = (args.output / "Discovered-debug.sources").read_text(encoding="ascii").splitlines()
    if discovery_index != ["ABC1"] + [
            path.encode().hex() + " " + source.read_bytes().hex() for path, source in discovered.items()]:
        raise RuntimeError("unopened AS3 dependency lost its exact source path or bytes")
    if args.binary_bases:
        index = (args.output / "BinaryDocument-debug.sources").read_text(encoding="ascii").splitlines()
        source = (args.output / "BinaryDocument.as3").read_bytes()
        if index != ["ABC1", b"/project/BinaryDocument.as3".hex() + " " + source.hex()]:
            raise RuntimeError("binary superclass changed the authored source index")
    if mixed_library and mixed_library.is_file():
        index = (args.output / "MixedBase-debug.sources").read_text(encoding="ascii").splitlines()
        root = b"/source-tree/mixed/AuthorBase.as".hex() + " " + mixed_source.read_bytes().hex()
        if len(index) != 3 or index[0] != "ABC1" or index[2] != root:
            raise RuntimeError("SWC chain lost the source at its root")
    expected = ["ABC1"] + [path.encode().hex() + " " + source.read_bytes().hex() for path, source in paths.items()]
    if (args.output / "Inherited-debug.sources").read_text(encoding="ascii").splitlines() != expected:
        raise RuntimeError("source index lost an authored class or included binary library bytes")
    for title, names in projects.items():
        event_index = (args.output / f"{title}-debug.sources").read_text(encoding="ascii").splitlines()
        selected = [f"/project/{title}.as3"] + [f"/project/demo/Native{name}.as3" for name in names]
        if event_index[0] != "ABC1" or set(event_index[1:]) != {
                path.encode().hex() + " " + events[path].read_bytes().hex() for path in selected}:
            raise RuntimeError(f"source index lost an authored class in {title}")
    abstract_index = (args.output / "Constructors-debug.sources").read_text(encoding="ascii").splitlines()
    for name in ("IReading.as3", "IScore.as3"):
        encoded_path = f"/project/rules/{name}".encode().hex()
        encoded_source = (args.sources / "inheritance" / name).read_bytes().hex()
        if encoded_path + " " + encoded_source not in abstract_index:
            raise RuntimeError(f"source index omitted selected interface {name}")
    check_symbols(args.output / "Inherited-labeled.swf")
    if args.playback:
        check_playback(args.playback, args.output)
    if args.debugger:
        subprocess.run([args.debugger, "--inheritance", args.output / "Inherited-debug.swf",
                        args.output / "Inherited-debug.sources"], check=True, timeout=30)
    print(result.stdout.strip())


if __name__ == "__main__":
    main()
