#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Measure Flash Player 9 catalogue lookup in a real AVM2 movie.
# RU: Проверить поиск определений каталога Flash Player 9 в настоящем фильме AVM2.
import argparse
import csv
import json
from pathlib import Path
import struct
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree
from zipfile import ZipFile
import zlib


# EN: Associate individual declarations with registered cases. CTest runs those cases separately.
# RU: Сопоставить объявления с зарегистрированными проверками, которые CTest запускает отдельно.
REFERENCE_CASES = {
    ("flash.display::BitmapData", "instance", "method", "fillRect", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::BitmapData", "instance", "method", "getPixel32", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::BitmapData", "instance", "method", "getPixels", ""):
        "flashvm_swf9_reference_bitmapdata_rectangle_rounding",
    ("flash.display::DisplayObject", "instance", "get", "name", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.display::InteractiveObject", "instance", "set", "focusRect", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.display::Sprite", "instance", "set", "buttonMode", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.events::FocusEvent", "instance", "get", "relatedObject", ""):
        "flashvm_swf9_reference_focus_root_movie",
    ("flash.media::SoundMixer", "static", "get", "bufferTime", ""):
        "flashvm_swf9_reference_soundmixer_buffertime",
    ("flash.media::SoundMixer", "static", "set", "bufferTime", ""):
        "flashvm_swf9_reference_soundmixer_buffertime",
    ("flash.display::Stage", "instance", "set", "focus", ""):
        "flashvm_swf9_reference_focus_stage",
}


# EN: Map each covered trait in the two movie families to the unoptimized CTest case.
# RU: Сопоставить проверяемые объявления двух семейств фильмов с тестами CTest без оптимизации.
CORPUS_CASES = {
    "flashvm_swf9_GeometryMethods_false": (
        ("flash.geom::Point", "instance", "constructor", ("Point",)),
        ("flash.geom::Point", "instance", "method", ("toString",)),
        ("flash.geom::Point", "instance", "slot", ("x", "y")),
        ("flash.geom::Point", "static", "method", ("distance", "interpolate", "polar")),
        ("flash.geom::Rectangle", "instance", "constructor", ("Rectangle",)),
        ("flash.geom::Rectangle", "instance", "method", ("containsRect", "inflatePoint", "offsetPoint")),
        ("flash.geom::Rectangle", "instance", "slot", ("x", "y", "width", "height")),
        ("flash.geom::Matrix", "instance", "constructor", ("Matrix",)),
        ("flash.geom::Matrix", "instance", "method",
         ("clone", "deltaTransformPoint", "invert", "toString", "transformPoint")),
    ),
    "flashvm_swf9_Player9Library_false": (
        ("flash.accessibility::AccessibilityProperties", "instance", "constructor", ("AccessibilityProperties",)),
        ("flash.accessibility::AccessibilityProperties", "instance", "slot", ("name", "silent")),
        ("flash.media::ID3Info", "instance", "constructor", ("ID3Info",)),
        ("flash.media::ID3Info", "instance", "slot", ("album", "artist")),
        ("flash.media::SoundLoaderContext", "instance", "constructor", ("SoundLoaderContext",)),
        ("flash.media::SoundLoaderContext", "instance", "slot", ("bufferTime", "checkPolicyFile")),
        ("flash.media::SoundTransform", "instance", "constructor", ("SoundTransform",)),
        ("flash.media::SoundTransform", "instance", "get", ("volume", "pan", "leftToLeft", "leftToRight", "rightToRight")),
        ("flash.media::SoundTransform", "instance", "set", ("pan", "leftToRight")),
        ("flash.net::URLRequestHeader", "instance", "constructor", ("URLRequestHeader",)),
        ("flash.net::URLRequestHeader", "instance", "slot", ("name", "value")),
        ("flash.events::NetStatusEvent", "instance", "get", ("info",)),
        ("flash.events::SyncEvent", "instance", "get", ("changeList",)),
    ),
}

for case, groups in CORPUS_CASES.items():
    for owner, side, kind, members in groups:
        for member in members:
            REFERENCE_CASES[(owner, side, kind, member, "")] = case


# EN: Read qualified definition names in stable order from the supplied SDK catalogue.
# RU: Прочитать полные имена определений из каталога SDK в устойчивом порядке.
def definitions(playerglobal):
    with ZipFile(playerglobal) as library:
        catalogue = ElementTree.fromstring(library.read("catalog.xml"))
    names = {node.attrib["id"].replace(":", "::", 1) for node in catalogue.iter()
             if node.tag.rsplit("}", 1)[-1] == "def"}
    if not names:
        raise ValueError("The supplied playerglobal.swc has no catalogue definitions")
    return sorted(names)


# EN: Write and compile the lookup fixture using the supplied SWC and Flex compiler.
# RU: Записать и собрать проверку поиска с указанными SWC и компилятором Flex.
def compile_movie(work, mxmlc, playerglobal, names):
    source = work / "Player9Definitions.as"
    source.write_text("""package {
    import flash.display.Sprite;
    import flash.utils.getDefinitionByName;

    public class Player9Definitions extends Sprite {
        public function Player9Definitions() {
            var names:Array = %s;
            for each (var name:String in names) {
                try {
                    getDefinitionByName(name);
                    trace(name + "|resolved");
                } catch (error:ReferenceError) {
                    if (error.errorID != 1065) {
                        throw error;
                    }
                    trace(name + "|missing");
                }
            }
        }
    }
}
""" % json.dumps(names, ensure_ascii=True), encoding="ascii")
    config = work / "flex-config.xml"
    config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n', encoding="ascii")
    movie = source.with_suffix(".swf")
    subprocess.run((mxmlc, "-load-config=" + str(config), "-compiler.external-library-path=" + str(playerglobal),
                    "-target-player=9.0.0", "-swf-version=9", "-compiler.omit-trace-statements=false",
                    "-output=" + str(movie), source), check=True, stdout=subprocess.DEVNULL, timeout=90)
    return movie


# EN: Compare lookup traces between the reference runner and both FlashVM engines.
# RU: Сравнить трассы поиска контрольного запуска и обоих движков FlashVM.
def check(work, args, names):
    movie = compile_movie(work, args.mxmlc, args.playerglobal, names)
    output = subprocess.check_output((args.runner, "--timeline", "1", movie), text=True, timeout=30)
    rows = [line.split("|") for line in output.splitlines()]
    if any(len(row) != 2 or row[1] not in ("resolved", "missing") for row in rows) or (
            [row[0] for row in rows] != names):
        raise RuntimeError("The movie did not report every catalogue definition once, in order")
    trace = work / "lookup.txt"
    trace.write_text(output, encoding="utf-8")
    subprocess.run((args.playback, trace, movie), check=True, timeout=30)
    return rows


# EN: Extract the ABC tags from the supplied SDK movie without running it.
# RU: Извлечь теги ABC из фильма SDK без выполнения кода.
def catalogue_blocks(playerglobal):
    with ZipFile(playerglobal) as library:
        movie = library.read("library.swf")
    if len(movie) < 8 or movie[:3] not in (b"FWS", b"CWS") or movie[3] != 9:
        raise ValueError("Expected a SWF 9 library in playerglobal.swc")
    size = struct.unpack_from("<I", movie, 4)[0]
    if size < 9:
        raise ValueError("Invalid Player 9 library size")
    payload = movie[8:]
    if movie[:3] == b"CWS":
        decoder = zlib.decompressobj()
        payload = decoder.decompress(payload, size - 7)
        if not decoder.eof or decoder.unused_data:
            raise ValueError("Invalid compressed Player 9 library")
    if len(payload) != size - 8:
        raise ValueError("Player 9 library length does not match the SWF header")
    offset = (5 + 4 * (payload[0] >> 3) + 7) // 8 + 4
    while offset + 2 <= len(payload):
        header = struct.unpack_from("<H", payload, offset)[0]
        offset += 2
        tag, length = header >> 6, header & 63
        if length == 63:
            length = struct.unpack_from("<I", payload, offset)[0]
            offset += 4
        end = offset + length
        if end > len(payload):
            raise ValueError("Truncated Player 9 library tag")
        if tag == 0 and not length and end == len(payload):
            return
        if tag in (72, 82):
            start = offset if tag == 72 else payload.index(b"\0", offset + 4, end) + 1
            yield payload[start:end]
        offset = end
    raise ValueError("Player 9 library does not end with an End tag")


# EN: Generate the member inventory and leave behaviour unverified by default.
# RU: Сформировать список членов с непроверенным поведением по умолчанию.
def write_matrix(work, args, definitions):
    files = []
    for index, block in enumerate(catalogue_blocks(args.playerglobal)):
        name = f"{index}.abc"
        (work / name).write_bytes(block)
        files.append(name)
    if not files:
        raise ValueError("Player 9 library contains no ABC tags")
    output = subprocess.check_output((args.members, *files), cwd=work, encoding="utf-8", timeout=30)
    members = tuple(tuple(row.split("\t")) for row in output.splitlines())
    if any(len(row) != 5 or not row[0] or not row[3] for row in members):
        raise ValueError("Invalid member records from the Player 9 library")
    lookup = dict(definitions)
    rows = sorted({row for row in members if row[0] in lookup})
    if not rows:
        raise ValueError("None of the Player 9 library members match the catalogue")
    with args.matrix.open("w", encoding="utf-8", newline="") as matrix:
        writer = csv.writer(matrix, delimiter="\t", lineterminator="\n")
        writer.writerow(("definition", "side", "kind", "member", "namespace", "lookup", "reference_case"))
        for name, result in definitions:
            writer.writerow((name, "", "definition", "", "", result, "unverified"))
        for row in rows:
            writer.writerow((*row, lookup[row[0]], REFERENCE_CASES.get(row, "unverified")))
    print(f"{len(rows)} statically declared members and constructors from "
          f"{len({row[0] for row in rows})} definitions")


# EN: Print checked lookup results. A resolved definition alone says nothing about its members.
# RU: Напечатать результаты поиска определений. Члены найденного определения здесь не проверяются.
def main():
    parser = argparse.ArgumentParser(description="Check lookup for every Player 9 catalogue definition")
    for path in ("mxmlc", "playerglobal", "runner", "playback"):
        parser.add_argument("--" + path, type=lambda value: Path(value).resolve(), required=True)
    for path in ("members", "matrix"):
        parser.add_argument("--" + path, type=lambda value: Path(value).resolve())
    parser.add_argument("--require-all", action="store_true", help="Fail if any SDK definition is unavailable")
    args = parser.parse_args()
    if bool(args.members) != bool(args.matrix):
        parser.error("--members and --matrix must be supplied together")
    names = definitions(args.playerglobal)
    with TemporaryDirectory(prefix="swf9-definitions-") as work:
        rows = check(Path(work), args, names)
        if args.matrix:
            write_matrix(Path(work), args, rows)
    for name, result in rows:
        print(f"{name}\t{result}")
    resolved = sum(result == "resolved" for _, result in rows)
    print(f"{resolved} resolved, {len(rows) - resolved} missing, {len(rows)} catalogue definitions")
    if args.require_all and resolved != len(rows):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
