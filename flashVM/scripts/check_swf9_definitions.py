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

from swf9_behavior_cases import REFERENCE_CASES
from swf9_constant_cases import CATALOGUE_CASE, check_literals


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
    return compile_source(work, mxmlc, playerglobal, source)


# EN: Compile a temporary SWF 9 fixture against the supplied reference SDK.
# RU: Собрать временную проверку SWF 9 с эталонным SDK.
def compile_source(work, mxmlc, playerglobal, source):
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
def catalogue_blocks(playerglobal, expected_version=9):
    with ZipFile(playerglobal) as library:
        movie = library.read("library.swf")
    if len(movie) < 8 or movie[:3] not in (b"FWS", b"CWS") or movie[3] != expected_version:
        raise ValueError(f"Expected a SWF {expected_version} library in playerglobal.swc")
    size = struct.unpack_from("<I", movie, 4)[0]
    if size < 9:
        raise ValueError("Invalid playerglobal library size")
    payload = movie[8:]
    if movie[:3] == b"CWS":
        decoder = zlib.decompressobj()
        payload = decoder.decompress(payload, size - 7)
        if not decoder.eof or decoder.unused_data:
            raise ValueError("Invalid compressed playerglobal library")
    if len(payload) != size - 8:
        raise ValueError("playerglobal library length does not match the SWF header")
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
            raise ValueError("Truncated playerglobal library tag")
        if tag == 0 and not length and end == len(payload):
            return
        if tag in (72, 82):
            start = offset if tag == 72 else payload.index(b"\0", offset + 4, end) + 1
            yield payload[start:end]
        offset = end
    raise ValueError("playerglobal library does not end with an End tag")


# EN: Read declarations and optional scalar values from the SDK's ABC tags.
# RU: Прочитать объявления и доступные скаляры из тегов ABC в SDK.
def read_members(work, args, definitions, expected_version=9):
    files = []
    for index, block in enumerate(catalogue_blocks(args.playerglobal, expected_version)):
        name = f"{index}.abc"
        (work / name).write_bytes(block)
        files.append(name)
    if not files:
        raise ValueError("playerglobal library contains no ABC tags")
    output = subprocess.check_output((args.members, "--literals", *files), cwd=work, encoding="utf-8", timeout=30)
    declared = set(dict(definitions))
    rows = set()
    literals = {}
    for line in output.splitlines():
        fields = tuple(line.split("\t"))
        if len(fields) not in (5, 7) or not fields[0] or not fields[3]:
            raise ValueError(f"Invalid member record from the playerglobal library: {line!r}")
        row = fields[:5]
        if row[0] not in declared:
            continue
        rows.add(row)
        if len(fields) == 7:
            if row in literals and literals[row] != fields[5:]:
                raise ValueError(f"Conflicting SDK literals for {row}")
            literals[row] = fields[5:]
    if not rows:
        raise ValueError("None of the playerglobal library members match the catalogue")
    return rows, literals


# EN: Write member evidence after the SDK's literal comparisons have passed.
# RU: Записать проверки членов после успешного сравнения литералов SDK.
def write_matrix(args, definitions, rows, literals):
    lookup = dict(definitions)
    missing = REFERENCE_CASES.keys() - rows
    if missing:
        raise ValueError(f"Reference cases for absent Player 9 declarations: {sorted(missing)}")
    with args.matrix.open("w", encoding="utf-8", newline="") as matrix:
        writer = csv.writer(matrix, delimiter="\t", lineterminator="\n")
        writer.writerow(("definition", "side", "kind", "member", "namespace", "lookup",
                         "reference_case", "literal_case"))
        for name, result in definitions:
            writer.writerow((name, "", "definition", "", "", result, "unverified", ""))
        for row in sorted(rows):
            writer.writerow((*row, lookup[row[0]], REFERENCE_CASES.get(row, "unverified"),
                             CATALOGUE_CASE if row in literals else ""))
    print(f"{len(rows)} statically declared members and constructors from "
          f"{len({row[0] for row in rows})} definitions; {len(REFERENCE_CASES.keys() | literals.keys())} linked to test cases")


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
            members, literals = read_members(Path(work), args, rows)
            check_literals(Path(work), args, literals, compile_source)
            write_matrix(args, rows, members, literals)
    for name, result in rows:
        print(f"{name}\t{result}")
    resolved = sum(result == "resolved" for _, result in rows)
    print(f"{resolved} resolved, {len(rows) - resolved} missing, {len(rows)} catalogue definitions")
    if args.require_all and resolved != len(rows):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
