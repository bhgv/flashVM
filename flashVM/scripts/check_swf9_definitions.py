#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Measure Flash Player 9 catalogue lookup in a real AVM2 movie.
# RU: Проверить поиск определений каталога Flash Player 9 в настоящем фильме AVM2.
import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
from xml.etree import ElementTree
from zipfile import ZipFile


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


# EN: Print checked lookup results. A resolved definition alone says nothing about its members.
# RU: Напечатать результаты поиска определений. Члены найденного определения здесь не проверяются.
def main():
    parser = argparse.ArgumentParser(description="Check lookup for every Player 9 catalogue definition")
    for path in ("mxmlc", "playerglobal", "runner", "playback"):
        parser.add_argument("--" + path, type=lambda value: Path(value).resolve(), required=True)
    parser.add_argument("--require-all", action="store_true", help="Fail if any SDK definition is unavailable")
    args = parser.parse_args()
    names = definitions(args.playerglobal)
    with TemporaryDirectory(prefix="swf9-definitions-") as work:
        rows = check(Path(work), args, names)
    for name, result in rows:
        print(f"{name}\t{result}")
    resolved = sum(result == "resolved" for _, result in rows)
    print(f"{resolved} resolved, {len(rows) - resolved} missing, {len(rows)} catalogue definitions")
    if args.require_all and resolved != len(rows):
        raise SystemExit(1)


if __name__ == "__main__":
    main()
