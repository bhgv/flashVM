#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Build selected external XML sources for Player 9 with a Flex document class.
# RU: Собрать выбранные внешние исходники XML для Player 9 с классом документа Flex.

import argparse
from pathlib import Path
import re
import subprocess


FIXTURES = (
    "xml_abstract_equality", "xml_attribute", "xml_basic", "xml_child",
    "xml_children", "xml_copy", "xml_delete", "xml_descendants", "xml_elements",
    "xml_has_property_via_in", "xml_ignore_white", "xml_list_concat",
    "xml_namespace", "xml_namespace_methods", "xml_set_name", "xml_wildcard",
)  # Pinned Ruffle cases consumed by the SWF 9 XML acceptance run.
ENTRY_CALLS = {
    "xml_attribute": "Test.run();",
    "xml_basic": "Test.run();",
    "xml_children": "Test.test();",
    "xml_ignore_white": "new Test();",
}  # Entry bodies that need a separate Sprite document class under Flex.
EMPTY_SPRITE = re.compile(r"class Test extends Sprite\s*\{\s*\}\s*\}")
# xml_basic's original SWF tests root linkage after its top-level XML body.
ROOT_DIAGNOSTIC = b"TypeError: Error #2023: Class Test$ must inherit from Sprite to link to the root."


def prepare(fixture: Path, destination: Path) -> Path:
    """Write Flex entry sources and the corresponding trace into destination.

    EN: Read the original Test.as and output.txt from fixture. Return the entry
    path. Report a changed xml_basic linkage diagnostic instead of hiding it.
    RU: Прочитать исходные Test.as и output.txt из fixture и вернуть путь входа.
    Сообщить об изменении диагностики привязки xml_basic.
    """
    source = (fixture / "Test.as").read_text(encoding="utf-8-sig")
    trace = (fixture / "output.txt").read_bytes()
    destination.mkdir(parents=True, exist_ok=True)
    test = destination / "Test.as"
    entry = test
    if fixture.name in ENTRY_CALLS:
        entry = destination / "RunFixture.as"
        entry.write_text(
            "package {\n"
            "    import flash.display.Sprite;\n"
            "    public class RunFixture extends Sprite {\n"
            f"        public function RunFixture() {{ {ENTRY_CALLS[fixture.name]} }}\n"
            "    }\n"
            "}\n",
            encoding="utf-8",
        )
    if fixture.name == "xml_basic":
        source, count = re.subn(r"(?m)^[ \t]*Test\.run\(\);[ \t]*$", "", source)
        lines = trace.splitlines(keepends=True)
        if count != 1 or not lines or lines[-1].rstrip(b"\r\n") != ROOT_DIAGNOSTIC:
            raise ValueError(f"{fixture}: expected the original root linkage case")
        trace = b"".join(lines[:-1])
    match = EMPTY_SPRITE.search(source)
    if match and source[match.end():].strip():
        source = (
            source[:match.start()] + "class Test extends Sprite {\n"
            "    public function Test() {\n" + source[match.end():] + "\n    }\n}\n}\n"
        )
    test.write_text(source, encoding="utf-8")
    (destination / "output.txt").write_bytes(trace)
    return entry


def main() -> None:
    """Build the complete fixture list independently of the FlashVM executable.

    EN: Parse paths for Flex, playerglobal and the pinned corpus. A failed
    compiler exit stops the build and identifies the failing command.
    RU: Прочитать пути Flex, playerglobal и закреплённого корпуса. Ошибка
    компилятора останавливает сборку и показывает неудавшуюся команду.
    """
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--mxmlc", type=Path, required=True)
    parser.add_argument("--playerglobal", type=Path, required=True)
    parser.add_argument("corpus", type=Path, help="Ruffle tests/tests/swfs/avm2 directory")
    parser.add_argument("output", type=Path, help="directory for generated SWFs and expected traces")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    config = output / "flex.xml"
    config.write_text('<flex-config xmlns="http://www.adobe.com/2006/flex-config"/>\n', encoding="utf-8")
    compiler = [
        str(args.mxmlc.resolve()), f"-load-config={config}",
        f"-compiler.external-library-path={args.playerglobal.resolve()}",
        "-target-player=9.0.0", "-swf-version=9", "-compiler.debug=false",
        "-compiler.compress=false", "-compiler.omit-trace-statements=false",
        "-static-link-runtime-shared-libraries=true",
    ]
    for name in FIXTURES:
        destination = output / name
        entry = prepare(args.corpus / name, destination)
        for optimize in ("false", "true"):
            subprocess.run(
                compiler + [
                    f"-compiler.source-path={destination}", f"-compiler.optimize={optimize}",
                    f"-output={destination / (optimize + '.swf')}", str(entry),
                ],
                check=True,
            )


if __name__ == "__main__":
    main()
