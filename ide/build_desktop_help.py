# Copyright (c) 2026 bhgv
"""Pack themed DisVM help volumes. / Собрать тематические тома справки DisVM."""

import argparse
from pathlib import Path
import re
from shutil import copy2
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from as3_catalog import generated_articles
from build_course_help import write_course
from build_editor_catalog import catalog_records
from build_global_help import write_global, rewrite, ROOT as PROJECT_ROOT
from build_help_examples import EXAMPLES, SOURCES, compile_examples
from help_editable_examples import EditableExamples
from help_run_catalog import executable_cases
from help_review_catalog import review_rows
from build_editor_reference import guide_articles, language_articles
from build_tutorials import TUTORIALS, illustration, tutorial_sections
from editor_reference_data import (
    AVM1_EXTENSION_MEMBERS, AVM1_EXTENSION_ROOTS, AVM1_IMPLEMENTATION_NAMES, REFERENCE,
)

PROFILES = {"avm1": "as2", "limbo": "limbo", "as3": "as3"}  # AS1/AS2 share non-keyword declarations.


# EN: Keep API topics and implementation guides in the same volume.
# RU: Хранить темы API и руководства по реализации в одном томе.
def api_topic(profile, name, guide=False):
    if guide and name == "SWF_HISTORY":
        return "global-reference"
    if profile != "avm1":
        return profile
    if guide:
        if name.startswith(("TEXT_", "STRING_", "INPUT_TEXT", "STANDARD_TEXT", "STANDARD_STRING", "SWF_AUTHORED_TEXT", "SELECTION")):
            return "text"
        if name.startswith(("MOVIECLIP_", "MOVIECLIP-", "CLIP_", "BITMAP", "AVM1_DISPLAY", "AVM1_POINT", "AVM1_MOVIE_LOADER",
                            "SWF_BUTTON_GRID", "STAGE_QUALITY", "STAGE_VIEWPORT", "FOCAL_GRADIENT", "GRADIENT_STROKE", "BLUR_FILTER",
                            "COLOR_MATRIX_FILTER", "CONVOLUTION_FILTER", "ROUND_CURVE", "SCRIPT_STROKE")):
            return "graphics"
        if name.startswith(("ASINC", "ASYNC", "AS_CHANNEL_", "MUTEX_CHANNEL_", "TIMERS", "KEYBOARD", "MOUSE")):
            return "events-workers"
        if name.startswith(("STYX_", "AVM1_CONNECTION", "AVM1_NET_", "AVM1_SHARED_", "AVM1_XML_", "AVM1_URL",
                            "AVM1_HOST_", "FILE_CHANNELS", "AS_VARIABLE_")):
            return "files-network"
        if name.startswith(("AVM1_CAMERA", "AVM1_MICROPHONE", "AVM1_SOUND", "AVM1_VIDEO")):
            return "media"
        return "language"
    owner = name.split(".", 1)[0]
    if owner in {"String", "TextField", "TextFormat", "Selection"} or name.startswith("flash.text"):
        return "text"
    if owner in {"Button", "Color", "MovieClip", "MovieClipLoader", "Stage", "BitmapData"} or name.startswith(
            ("flash.display", "flash.filters", "flash.geom")):
        return "graphics"
    if owner in {"Async", "AsyncTask", "Channel", "Key", "Mouse", "Mutex", "Thread", "channel", "mutex", "thread",
                 "clearInterval", "clearTimeout", "setInterval", "setTimeout", "updateAfterEvent"}:
        return "events-workers"
    if owner in {"fs", "os", "vfs", "styxTerminal", "getURL", "LoadVars", "LocalConnection",
                 "NetConnection", "SharedObject", "XML", "XMLNode", "XMLSocket"} or name.startswith(
            ("flash.external", "flash.net")):
        return "files-network"
    if owner in {"Camera", "Microphone", "NetStream", "Sound", "Video", "stopAllSounds"}:
        return "media"
    return "language"


# EN: Write logical UTF-8 resources and record the owning topic of each file.
# RU: Записать ресурсы UTF-8 и сохранить тему каждого файла.
def write_tree(root, movies):
    topics = {}
    figures = {}
    image_link = re.compile(r"!\[[^\]]*\]\([^)]*?images/([\w.-]+\.svg)\)")

    def write(path, content, topic="catalog", copies=()):
        if path in topics or re.fullmatch(r"[\w./-]+", path, re.ASCII) is None:
            raise ValueError(f"duplicate or invalid help path: {path}")
        topics[path] = (topic, *copies)
        target = root / path
        target.parent.mkdir(parents=True, exist_ok=True)
        if isinstance(content, bytes):
            target.write_bytes(content)
        else:
            target.write_text(content, encoding="utf-8")

    def write_article(path, article, topic):
        write(path, article + "\n", topic)
        for name in image_link.findall(article):
            figures.setdefault(name, set()).add(topic)

    records = {lang: list(catalog_records(lang)) for lang in ("as1", "as2", "as3", "limbo")}
    for lang, rows in records.items():
        write(f"catalog/{lang}.tsv", table(row[1:] for row in rows))
    version = (REFERENCE.parents[1] / "flashVM/VERSION.txt").read_text(encoding="ascii").strip()
    metadata = (AVM1_EXTENSION_ROOTS, AVM1_EXTENSION_MEMBERS, AVM1_IMPLEMENTATION_NAMES)
    write("catalog/avm1-meta.txt", "\n".join("|" + "|".join(sorted(values)) + "|" for values in metadata))
    write("version.txt", version + "\n")
    for path in sorted((REFERENCE / "providers").glob("*.tsv")):
        write(f"providers/{path.name}", path.read_text(encoding="utf-8"))
    write("shortcuts.txt", (REFERENCE / "shortcuts.txt").read_text(encoding="utf-8"))
    editable = EditableExamples(write)
    course_lessons, aliases = write_course(write, editable)

    articles = {}
    searchable = {"en": [], "ru": []}
    def package_article(key, article):
        profile, locale, symbol = key
        if profile == "as3" and symbol in movies:
            name, expected = EXAMPLES[symbol]
            source = (SOURCES / f"{name}.as3").read_text(encoding="utf-8").rstrip()
            article = replace_example(article, locale, source, expected)
        article = editable.article(article, locale, profile)
        write_article("reference/" + "/".join(key) + ".md", article, api_topic(profile, symbol))
        articles[key] = article

    for key, article in language_articles():
        package_article(key, article)
    for key, article in generated_articles(records["as3"], articles):
        package_article(key, article)
    if movies:
        missing = {("as3", locale, symbol) for locale in ("en", "ru") for symbol in movies} - articles.keys()
        if missing:
            raise ValueError(f"runnable AS3 examples without help articles: {sorted(missing)}")
        for symbol in sorted(movies):
            name = EXAMPLES[symbol][0]
            path = f"examples/as3/{name}.hex"
            write(path, movies[symbol].hex(), "as3")
            write(f"examples/as3/{name}.as3", (SOURCES / f"{name}.as3").read_text(encoding="utf-8"), "as3")
            aliases.append((symbol, path, name))
    guides = {"en": [], "ru": []}
    global_articles = {}
    for locale, name, title, article in guide_articles():
        title_key = name.split(".", 1)[0]
        article = editable.article(article, locale, origin="flashVM/doc/" + name)
        write_article(f"guides/{name}", article, api_topic("avm1", title_key, guide=True))
        guides[locale].append((title, name, 3, article.lower()))
        if title_key == "SWF_HISTORY":
            global_articles[locale] = article

    # EN: Build search keys once for each profile and locale, retaining original Markdown.
    # RU: Подготовить поисковые ключи каждого профиля и языка, сохранив Markdown.
    for locale, entries in searchable.items():
        signatures = {row[1]: row[3] for row in records["as3"]}
        for (profile, language, name), article in articles.items():
            if profile == "as3" and language == locale:
                entries.append((name, f"reference/as3/{locale}/{name}.md", signatures.get(name, ""), article))
        for title, path, _, article in guides[locale]:
            entries.append((title, f"guides/{path}", "", article))
    for profile, lang in PROFILES.items():
        for locale in ("en", "ru"):
            index = []
            for _, name, kind, signature, summary, edition, *_ in records[lang]:
                if kind == "keyword":
                    continue
                key = (profile, locale, name)
                article = articles.get(key, "")
                if not article and profile == "avm1":
                    owner, separator, member = name.partition(".")
                    if owner == "os":
                        article = articles.get((profile, locale, "vfs" + separator + member), "")
                body = " ".join((signature, summary, article))
                index.append((name, name + ".md", edition, body.lower()))
            if profile == "avm1":
                index.extend(guides[locale])
            else:
                index.extend(row for row in guides[locale] if row[1].startswith("SWF_HISTORY."))
            write(f"index/{profile}/{locale}.tsv", table(index))

    for svg in sorted((REFERENCE / "images").glob("*.svg")):
        owners = sorted(figures.pop(svg.name, {"graphics"}))
        write_figure(write, svg, "images", owners[0], owners[1:])
    if figures:
        raise ValueError(f"missing reference diagrams: {', '.join(figures)}")

    sections = []
    lessons = []
    for english, russian, entries in tutorial_sections():
        topic = "lesson-" + "-".join(re.findall(r"[a-z0-9]+", english.lower()))
        sections.append((english, russian, len(lessons), len(entries)))
        lessons.extend(entries)
        for key, english, russian in entries:
            for locale, title, suffix in (("en", english, ".md"), ("ru", russian, ".ru.md")):
                name = key + suffix
                path = f"tutorials/{name}"
                origin = "ide/tutorials/" + name
                if path in course_lessons:
                    lesson = course_lessons[path]
                else:
                    # EN: Keep local diagrams in the lesson volume; other checked repository
                    # documents use their installed global pages and source previews.
                    # RU: Схемы оставить в томе урока; ссылки на документы проекта
                    # вести на установленные глобальные статьи и исходники.
                    lesson = rewrite(PROJECT_ROOT, origin, (TUTORIALS / name).read_text(encoding="utf-8"),
                        lambda relative: relative[len("ide/tutorials/"):] if relative.startswith("ide/tutorials/images/") else None)
                lesson = editable.article(lesson, locale, origin=origin)
                write(path, lesson, topic)
                searchable[locale].append((title, path, "", lesson))
            write_figure(write, TUTORIALS / "images" / f"{key}.svg", "tutorials/images", topic)
    # EN: The main Help menu and editor search share the same bilingual source.
    # RU: Общее меню справки и поиск редактора используют один двуязычный источник.
    if set(global_articles) != {"en", "ru"}:
        raise ValueError("missing bilingual SWF history reference")
    # EN: Convert supported project SVGs through the existing checked illustration format.
    # RU: Преобразовать поддерживаемые SVG проекта в существующий формат схем.
    def global_figure(source, target):
        try:
            width, height, drawing = illustration(source)
        except (ValueError, KeyError, OSError, SyntaxError):
            return None
        write(target, source.read_text(encoding="utf-8"), "global-reference")
        write(target + ".draw", f"{width}\t{height}\n{drawing}", "global-reference")
        return target

    components = write_global(write, global_figure, topics, editable=editable)
    write("examples/as3.tsv", table(aliases))
    runs = executable_cases(editable)
    write("examples/run.tsv", table(runs))
    write("examples/review.tsv", table(review_rows(editable, runs)))
    write("examples/projects.tsv", table((key, *value) for key, value in sorted(editable.projects.items())))
    write("examples/edit.tsv", table((key, *value) for key, value in sorted(editable.entries.items())))
    sections.append(("Global reference", "Глобальная справка", len(lessons), len(components) + 2))
    lessons.append(("global-index", "Full project contents", "Полное оглавление проекта"))
    lessons.append(("swf-history", "SWF 1–43 and Flash Player 1–32",
                    "История SWF 1–43 и Flash Player 1–32"))
    lessons.extend(("global-index-" + group, titles[0], titles[1]) for group, titles, count in components)
    for locale, suffix in (("en", ".md"), ("ru", ".ru.md")):
        article = global_articles[locale]
        # The tutorial alias lives one directory away from the guide.
        article = re.sub(r"\]\((SWF_HISTORY(?:\.ru)?\.md)\)", r"](../guides/\1)", article)
        write_article("tutorials/swf-history" + suffix, article, "global-reference")
    for locale, entries in searchable.items():
        write(f"search/as3-{locale}.tsv", table(sorted(entries)))
    write("tutorials/sections.tsv", table(sections))
    write("tutorials/lessons.tsv", table(lessons))
    write("locations.tsv", table((path, owners[0]) for path, owners in sorted(topics.items()) if owners[0] != "catalog" and not path.startswith("examples/edit/")))
    return topics



# EN: Show the exact packaged source and its expected trace in the API article.
# RU: Показать точный исходник из поставки и ожидаемый вывод в статье API.
def replace_example(article, locale, source, expected):
    heading = "Пример" if locale == "ru" else "Example"
    label = "Ожидаемый вывод" if locale == "ru" else "Expected output"
    prefix, marker, remainder = article.partition(f"## {heading}\n\n```actionscript\n")
    if not marker:
        raise ValueError(f"missing runnable example section: {article.splitlines()[0]}")
    _, end, suffix = remainder.partition("\n```")
    if not end:
        raise ValueError(f"unterminated runnable example: {article.splitlines()[0]}")
    return prefix + marker + source + end + f"\n\n{label}\n\n```\n{expected}\n```" + suffix


def write_figure(write, svg, directory, topic, copies=()):
    write(f"{directory}/{svg.name}", svg.read_text(encoding="utf-8"), topic, copies)
    width, height, drawing = illustration(svg)
    write(f"{directory}/{svg.name}.draw", f"{width}\t{height}\n{drawing}", topic, copies)


# EN: Write reproducible ZIPs, then describe their guest mount points.
# RU: Создать воспроизводимые ZIP и описать точки их монтирования у гостя.
def pack_tree(root, stage, movies):
    groups = {}
    for path, owners in sorted(write_tree(root, movies).items()):
        for topic in owners:
            groups.setdefault(topic, []).append(path)
    mounts = []
    for topic, paths in sorted(groups.items()):
        filename = topic + ".zip"
        with ZipFile(stage / filename, "w") as archive:
            for path in paths:
                item = ZipInfo(path)
                item.external_attr = 0o100644 << 16
                archive.writestr(item, (root / path).read_bytes(), ZIP_DEFLATED, compresslevel=9)
        target = "/help" if topic == "catalog" else f"/help/{topic}"
        mounts.append((target, f"help/{filename}"))
    (stage / "mounts.tsv").write_text(table(mounts), encoding="utf-8")
    (stage / ".manifest").write_text("".join(f"{path.name}\n" for path in sorted(stage.iterdir())),
                                     encoding="utf-8")


def table(rows):
    return "".join("\t".join(re.sub(r"[\t\r\n]", " ", str(cell)) for cell in row) + "\n" for row in rows)


# EN: Replace only generated files recorded by either version of the installer.
# RU: Заменить только сгенерированные файлы, учтённые любой версией установщика.
def install(stage, output):
    output.mkdir(parents=True, exist_ok=True)
    manifest = output / ".manifest"
    current = (stage / ".manifest").read_text(encoding="utf-8").splitlines()
    previous = manifest.read_text(encoding="utf-8").splitlines() if manifest.is_file() else []
    with TemporaryDirectory(prefix="help-install-", dir=output) as temporary:
        pending = Path(temporary)
        for name in (*current, ".manifest"):
            copy2(stage / name, pending / name)
        for name in current:
            (pending / name).replace(output / name)
        for name in set(previous) - set(current):
            path = output / name
            if output in path.resolve().parents and path.is_file():
                path.unlink()
        (pending / ".manifest").replace(manifest)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="directory for compressed help volumes")
    parser.add_argument("--install", type=Path, help="copy previously generated volumes")
    parser.add_argument("--disvm", type=Path, help="native desktop compiler runner for runnable examples")
    parser.add_argument("--examples-builder", type=Path, help="compiled help example build module")
    args = parser.parse_args()
    if bool(args.disvm) != bool(args.examples_builder):
        parser.error("--disvm and --examples-builder must be supplied together")
    output = args.output.resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    if args.install:
        install(args.install, output)
    else:
        with TemporaryDirectory(prefix="desktop-help-", dir=output.parent) as temporary:
            work = Path(temporary)
            volumes = work / "volumes"
            volumes.mkdir()
            compiled = compile_examples((args.disvm.resolve(),), args.examples_builder.resolve(), "--jit", work) \
                if args.disvm else {}
            movies = {symbol: compiled[name] for symbol, (name, _) in EXAMPLES.items()} if compiled else {}
            pack_tree(work / "files", volumes, movies)
            install(volumes, output)


if __name__ == "__main__":
    main()
