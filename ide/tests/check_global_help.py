# Copyright (c) 2026 bhgv
"""Verify coverage, language pairs, reachability and indexes in installed help ZIPs.
Проверить охват, языковые пары, достижимость и индексы установленной справки."""

import argparse
from collections import Counter
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from build_tutorials import TUTORIALS, illustration, tutorial_sections
from build_global_help import ROOT, MAX_SHARD, inventory, reader_path, source_documents


# EN: Follow the installed Tutorials index to the paired lesson, then verify both
# editable source payloads and the full guide in each language.
# RU: Пройти от указателя уроков к парному уроку, затем проверить обе
# редактируемые копии исходников и полное руководство в каждой локали.
def check_external_functions(directory, sections, lessons, read):
    group = [row.split("\t") for row in sections.splitlines()
             if row.startswith("External functions\tВнешние функции\t")]
    rows = [row.split("\t") for row in lessons.splitlines()]
    if len(group) != 1:
        raise RuntimeError("missing external functions in Tutorials")
    start, count = map(int, group[0][2:])
    if [row[0] for row in rows[start:start + count]] != ["external-functions"]:
        raise RuntimeError("external function tutorial outside its menu section")

    prefix = "flashVM/examples/embedding/lease_button/"
    names = (("LeaseButtonMovie.as", "LeaseButtonMovie.as3"),
             ("LeaseButtonProvider.b", "LeaseButtonProvider.b"))
    with ZipFile(directory / "example-source.zip") as source:
        for locale, suffix in (("en", ".md"), ("ru", ".ru.md")):
            article = read("tutorials/external-functions" + suffix)
            title = rows[start][1 if locale == "en" else 2]
            if not article.startswith("# " + title + "\n"):
                raise RuntimeError(f"wrong external functions lesson for {locale}")
            if reader_path(prefix + "README.md", locale) not in article:
                raise RuntimeError(f"missing installed full guide for {locale}")
            read(reader_path(prefix + "README.md", locale))
            for filename, draft in names:
                match = re.search(r"\[" + re.escape(filename) + r"\]\(examples/edit/" +
                                  locale + r"/(edit[0-9a-f]+)\.md\)", article)
                if match is None:
                    raise RuntimeError(f"{locale}: missing editable source {filename}")
                key = match[1]
                payload = source.read(f"examples/edit/{key}.txt")
                if payload != (draft + "\n").encode() + (ROOT / prefix / filename).read_bytes():
                    raise RuntimeError(f"{locale}: changed source payload {filename}")
                preview = source.read(f"examples/edit/{locale}/{key}.md").decode()
                if f"open-example/{key}" not in preview:
                    raise RuntimeError(f"{locale}: source has no Open in editor action")
            if "images/external-functions.svg" not in article:
                raise RuntimeError(f"{locale}: missing tutorial diagram")
        read("tutorials/images/external-functions.svg")
        read("tutorials/images/external-functions.svg.draw")
    print("PASS external functions tutorial menu, both languages, exact AS3/Dis sources and guide")


# EN: Follow all six Help routes by first lesson key. Check both search indexes, the
# full installed titles and the SVG and drawing commands the reader actually receives.
# RU: Пройти шесть команд справки по ключу первого урока. Сверить оба поисковых
# индекса, заголовки, SVG и команды рисования, полученные ридером из поставки.
def check_learning_routes(directory, sections, lessons, read):
    groups = {row[0]: row for row in (line.split("\t") for line in sections.splitlines())}
    rows = [line.split("\t") for line in lessons.splitlines()]
    shelf = ET.parse(ROOT / "ide/as3/shelf/desktop.xml")
    commands = {entry.get("action"): (entry.get("label"), entry.get("label_ru"))
                for entry in shelf.findall("./menu[@label='Help']/command")}
    files = {entry.get("action"): (entry.get("label"), entry.get("label_ru"))
             for entry in shelf.findall("./menu[@label='Files']/command")}
    if commands.get("global-index") != ("Help", "Справ.") or "help" in commands:
        raise RuntimeError("shelf Help must open the installed global index")
    for lang in ("en", "ru"):
        if not read(f"global/{lang}/index.md").startswith("# "):
            raise RuntimeError(f"missing global Help landing page for {lang}")
    if "viewer-3d" in commands or files.get("viewer-3d") != ("3D viewer", "Просмотр 3D"):
        raise RuntimeError("3D viewer must be in Files, not Help")
    expected = {"native-c-start": 6, "native-c-api-callback": 3,
                "fre-c-start": 9, "fre-c-api-context": 3,
                "flash-3d-start": 12, "flash-3d-api-camera": 3}
    with ZipFile(directory / "catalog.zip") as archive:
        search = {lang: set(line.split("\t")[1] for line in
                            archive.read(f"search/as3-{lang}.tsv").decode().splitlines())
                  for lang in ("en", "ru")}
    seen = set()
    for en, ru, entries in tutorial_sections():
        route = entries[0][0]
        if route not in expected:
            continue
        if commands.get(route) != (en, ru) or groups[en][1] != ru:
            raise RuntimeError(f"Help label mismatch for {route}")
        start, count = map(int, groups[en][2:])
        if count != expected.pop(route) or rows[start:start + count] != [list(row) for row in entries]:
            raise RuntimeError(f"Wrong installed course range for {route}")
        for key, title, translated in entries:
            seen.add(key)
            picture = f"images/{key}.svg"
            raw = TUTORIALS / picture
            width, height, drawing = illustration(raw)
            if (read("tutorials/" + picture) != raw.read_text(encoding="utf-8") or
                    read("tutorials/" + picture + ".draw") != f"{width}\t{height}\n{drawing}"):
                raise RuntimeError(f"Changed illustration for {key}")
            for locale, suffix, heading in (("en", ".md", title), ("ru", ".ru.md", translated)):
                path = "tutorials/" + key + suffix
                article = read(path)
                if (path not in search[locale] or not article.startswith("# " + heading + "\n") or
                        "](" + picture + ")" not in article):
                    raise RuntimeError(f"Incomplete installed tutorial {path}")
    if expected or not {"viewer-3d", "viewer-3d-stl", "viewer-3d-rig", "viewer-3d-time", "fre-c-bytes", "fre-c-bitmap", "fre-c-array"}.issubset(seen):
        raise RuntimeError(f"Unreachable learning routes {expected}")
    print(f"PASS six right shelf routes, {len(seen)} bilingual pages, search, SVG and reader drawings")


# EN: Read each logical asset using the same volume map as the IDE; fail on a missing member.
# RU: Читать логические ресурсы через карту томов IDE; сообщить об отсутствующем файле.
def check(directory, require_translations=False):
    with ZipFile(directory / "catalog.zip") as archive:
        locations = dict(row.split("\t") for row in archive.read("locations.tsv").decode().splitlines())
        sections = archive.read("tutorials/sections.tsv").decode()
        lessons = archive.read("tutorials/lessons.tsv").decode()
        if "Global reference\tГлобальная справка" not in sections or "global-index\t" not in lessons:
            raise RuntimeError("global navigation is not in the installed Help menu")
        as3 = {row[0]: row[1] for row in (line.split("\t") for line in
               archive.read("catalog/as3.tsv").decode().splitlines())}
        shards = {locale: archive.read(f"search/global-{locale}.tsv").decode().splitlines()
                  for locale in ("en", "ru")}
        quick = {locale: archive.read(f"search/quick-{locale}.tsv").decode().splitlines()
                 for locale in ("en", "ru")}
    volumes = {name: ZipFile(directory / (name + ".zip")) for name in set(locations.values())}

    # EN: Read a checked location without trusting a filename from the document itself.
    # RU: Читать проверенный адрес, не доверяя имени файла, полученному из статьи.
    def read(path):
        return volumes[locations[path]].read(path).decode()

    try:
        check_external_functions(directory, sections, lessons, read)
        check_learning_routes(directory, sections, lessons, read)
        # EN: Check the real public owner and both installed localized API articles.
        # RU: Проверить настоящего владельца и установленные статьи API на двух языках.
        owner = "flash.events.TouchEvent"
        expected_touch = (
            "TOUCH_BEGIN", "TOUCH_END", "TOUCH_MOVE", "TOUCH_TAP",
            "TOUCH_OVER", "TOUCH_OUT", "TOUCH_ROLL_OVER", "TOUCH_ROLL_OUT",
            "touchPointID", "isPrimaryTouchPoint", "localX", "localY",
            "stageX", "stageY", "sizeX", "sizeY",
            "pressure", "relatedObject", "ctrlKey", "altKey",
            "shiftKey", "commandKey", "controlKey", "isRelatedObjectInaccessible",
            "clone", "toString", "updateAfterEvent",
        )
        if as3.get(owner) != "class" or any(
                as3.get(owner + "." + member) !=
                ("constant" if member.startswith("TOUCH_") else
                 "method" if member in ("clone", "toString", "updateAfterEvent") else "property")
                for member in expected_touch):
            raise RuntimeError("TouchEvent catalogue missing class or verified member")
        if any(name.startswith("flash.events.Event.TOUCH_") for name in as3):
            raise RuntimeError("TouchEvent constant has the wrong public owner")
        for locale in ("en", "ru"):
            prefix = f"reference/as3/{locale}/{owner}"
            if "FP10.1" not in read(prefix + ".md"):
                raise RuntimeError(f"missing 10.1 profile in {locale} TouchEvent article")
            for member in expected_touch:
                read(prefix + "." + member + ".md")
        # EN: Verify static Multitouch classes, properties and mode constants.
        # RU: Проверить статические классы, свойства и константы Multitouch.
        modes = ("NONE", "GESTURE", "TOUCH_POINT")
        capabilities = ("inputMode", "maxTouchPoints", "supportsTouchEvents",
                        "supportsGestureEvents", "supportedGestures")
        for owner, members, kind in (
                ("flash.ui.Multitouch", capabilities, "property"),
                ("flash.ui.MultitouchInputMode", modes, "constant")):
            if as3.get(owner) != "class" or any(
                    as3.get(owner + "." + member) != kind for member in members):
                raise RuntimeError(f"incomplete {owner} catalogue")
            for locale in ("en", "ru"):
                prefix = f"reference/as3/{locale}/{owner}"
                read(prefix + ".md")
                for member in members:
                    read(prefix + "." + member + ".md")
        # EN: Check gesture type and member ownership in both installed languages.
        # RU: Проверить классы и владение членами жестов на двух языках.
        if any(name.startswith("flash.events.Event.GESTURE_") for name in as3):
            raise RuntimeError("gesture constant has the wrong public owner")
        gesture_classes = (
            ("flash.events.GestureEvent", ("phase", "localX", "localY", "stageX", "stageY", "ctrlKey", "altKey", "shiftKey", "commandKey", "controlKey"), ("GESTURE_TWO_FINGER_TAP",), ("clone", "toString", "updateAfterEvent")),
            ("flash.events.TransformGestureEvent", ("scaleX", "scaleY", "rotation", "offsetX", "offsetY"), ("GESTURE_PAN", "GESTURE_ROTATE", "GESTURE_SWIPE", "GESTURE_ZOOM"), ("clone", "toString")),
            ("flash.events.PressAndTapGestureEvent", ("tapLocalX", "tapLocalY", "tapStageX", "tapStageY"), ("GESTURE_PRESS_AND_TAP",), ("clone", "toString")),
            ("flash.events.GesturePhase", (), ("ALL", "BEGIN", "END", "UPDATE"), ()),
        )
        for owner, properties, constants, methods in gesture_classes:
            if as3.get(owner) != "class":
                raise RuntimeError(f"missing class {owner}")
            for members, kind in ((properties, "property"), (constants, "constant"), (methods, "method")):
                for member in members:
                    if as3.get(owner + "." + member) != kind:
                        raise RuntimeError(f"missing {owner}.{member}")
                    for locale in ("en", "ru"):
                        read(f"reference/as3/{locale}/{owner}.{member}.md")
            for locale in ("en", "ru"):
                read(f"reference/as3/{locale}/{owner}.md")
        pairs, sources = inventory()
        rows = [line.split("\t") for line in read("global/sources.tsv").splitlines()]
        expected = {path.relative_to(ROOT).as_posix() for path in source_documents()}
        if {row[0] for row in rows} != expected:
            raise RuntimeError("the installed source inventory differs from the project")
        expected_pages = {reader_path(key, locale) for key in pairs for locale in ("en", "ru")}
        if {row[4] for row in rows} != expected_pages or len(rows) != len(expected_pages):
            raise RuntimeError("lost or duplicated document/language pair")
        missing = Counter()
        machine = Counter()
        bilingual = Counter()
        for source, key, locale, original, path in rows:
            text = read(path)
            counterpart = reader_path(key, "ru" if locale == "en" else "en")
            if counterpart not in text or source not in text:
                raise RuntimeError(f"source provenance or language link missing: {path}")
            if ("Machine translation; verify" in text or "Машинный перевод; технические" in text):
                machine[locale] += 1
            if ("Bilingual original; both authored" in text or "Двуязычный оригинал; сохранены" in text):
                bilingual[locale] += 1
            if locale != original:
                missing[locale] += 1
                notice = "Translation unavailable" if locale == "en" else "Перевод отсутствует"
                if notice not in text:
                    raise RuntimeError(f"unmarked translation fallback: {path}")

        # Restrict verification to generated logical links, retaining authored external URLs.
        local = re.compile(r"\]\((global/[^)#]+)(?:#[^)]*)?\)")
        visited = set()
        queue = ["global/en/index.md", "global/ru/index.md"]
        while queue:
            path = queue.pop()
            if path in visited:
                continue
            visited.add(path)
            for target in local.findall(read(path)):
                if target not in locations:
                    raise RuntimeError(f"broken internal link {path}: {target}")
                if target.endswith(".md") and target not in visited:
                    queue.append(target)
        if expected_pages - visited:
            raise RuntimeError(f"unreachable documentation pages: {len(expected_pages - visited)}")
        for locale, names in shards.items():
            # EN: The optional AS3 pass must not omit, reorder or replace full-text parts.
            # RU: Первый проход AS3 не должен пропускать, переставлять или заменять полные тексты.
            order = quick[locale]
            if not names or len(order) <= len(names) or order[-len(names):] != names:
                raise RuntimeError(f"incomplete {locale} search queue")
            titles = []
            for name in order[:-len(names)]:
                text = read(name)
                if not text or len(text.encode()) > MAX_SHARD:
                    raise RuntimeError(f"invalid title index: {name}")
                titles.extend(text.splitlines())
            expected_titles = []
            covered = set()
            for name in names:
                text = read(name)
                if len(text.encode()) > MAX_SHARD:
                    raise RuntimeError(f"oversized full-text search index: {name}")
                for line in text.splitlines():
                    title, path, source, body = line.split("\t")
                    expected_titles.append(f"{title}\t{path}\t\t")
                    if path not in locations:
                        raise RuntimeError(f"unresolvable search result: {path}")
                    covered.add(source.split(" ", 1)[0])
            if titles != expected_titles:
                raise RuntimeError(f"incorrect {locale} titles or result targets")
            expected_sources = {row[0] for row in rows if row[2] == locale}
            if covered != expected_sources:
                raise RuntimeError(f"incomplete {locale} project search")
        print(f"PASS {len(expected)} original documents; {len(expected_pages)} language views; "
              f"{len(visited)} reachable pages; machine EN={machine['en']}, RU={machine['ru']}; "
              f"authored bilingual EN={bilingual['en']}, RU={bilingual['ru']}; "
              f"untranslated EN={missing['en']}, RU={missing['ru']}")
        if require_translations and missing:
            raise RuntimeError("untranslated articles remain")
    finally:
        for volume in volumes.values():
            volume.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("help", type=Path)
    parser.add_argument("--require-translations", action="store_true")
    args = parser.parse_args()
    check(args.help, args.require_translations)
