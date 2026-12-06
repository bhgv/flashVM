# Copyright (c) 2026 bhgv
"""Prepare the paired desktop's external VFS help tree. / Подготовить внешние файлы справки IDE."""

import argparse
from pathlib import Path
import re
from shutil import copy2
from tempfile import TemporaryDirectory

from build_editor_catalog import catalog_records
from build_editor_reference import guide_articles, language_articles, reference_details
from build_tutorials import TUTORIALS, illustration, tutorial_sections
from editor_reference_data import (
    AVM1_EXTENSION_MEMBERS, AVM1_EXTENSION_ROOTS, AVM1_IMPLEMENTATION_NAMES, AVM1_LEGACY_NAMES, REFERENCE,
)

PROFILES = {"avm1": "as2", "limbo": "limbo", "as3": "as3"}  # AS1/AS2 share non-keyword declarations.


def write_tree(root):
    # EN: Keep filenames compatible with the restricted VFS resource reader.
    # RU: Сохранять имена, допустимые для чтения ресурсов из VFS.
    def write(path, content):
        path = root / path
        if path.exists():
            raise ValueError(f"duplicate help file: {path.relative_to(root)}")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")

    records = {lang: list(catalog_records(lang)) for lang in ("as1", "as2", "as3", "limbo")}
    for lang, rows in records.items():
        write(f"catalog/{lang}.tsv", table(row[1:] for row in rows))
    version = (REFERENCE.parents[1] / "flashVM/VERSION.txt").read_text(encoding="ascii").strip()
    metadata = (AVM1_EXTENSION_ROOTS, AVM1_EXTENSION_MEMBERS, AVM1_LEGACY_NAMES | AVM1_IMPLEMENTATION_NAMES)
    write("catalog/avm1-meta.txt", "\n".join("|" + "|".join(sorted(values)) + "|" for values in metadata))
    write("version.txt", version + "\n")
    for path in sorted((REFERENCE / "providers").glob("*.tsv")):
        write(f"providers/{path.name}", path.read_text(encoding="utf-8"))
    write("shortcuts.txt", (REFERENCE / "shortcuts.txt").read_text(encoding="utf-8"))

    articles = {}
    details = {}
    for key, article in language_articles():
        write("reference/" + "/".join(key) + ".md", article + "\n")
        articles[key] = article
    for key, detail in reference_details():
        write("details/" + "/".join(key) + ".md", detail)
        details[key] = detail
    guides = {"en": [], "ru": []}
    for locale, name, title, article in guide_articles():
        write(f"guides/{name}", article + "\n")
        guides[locale].append((title, name, 3, article.lower()))

    # EN: Build search keys once for each profile and locale, retaining original Markdown.
    # RU: Подготовить поисковые ключи каждого профиля и языка, сохранив Markdown.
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
                    if owner in {"os", "styxRpc", "styxrpc"}:
                        article = articles.get((profile, locale, "vfs" + separator + member), "")
                body = " ".join((signature, summary, details.get(key, ""), article))
                index.append((name, name + ".md", edition, body.lower()))
            if profile == "avm1":
                index.extend(guides[locale])
            write(f"index/{profile}/{locale}.tsv", table(index))

    for directory, target in ((REFERENCE / "images", "images"), (TUTORIALS / "images", "tutorials/images")):
        for svg in sorted(directory.glob("*.svg")):
            write(f"{target}/{svg.name}", svg.read_text(encoding="utf-8"))
            width, height, drawing = illustration(svg)
            write(f"{target}/{svg.name}.draw", f"{width}\t{height}\n{drawing}")

    sections = []
    lessons = []
    for english, russian, entries in tutorial_sections():
        sections.append((english, russian, len(lessons), len(entries)))
        lessons.extend(entries)
        for key, _, _ in entries:
            for suffix in (".md", ".ru.md"):
                name = key + suffix
                write(f"tutorials/{name}", (TUTORIALS / name).read_text(encoding="utf-8"))
    write("tutorials/sections.tsv", table(sections))
    write("tutorials/lessons.tsv", table(lessons))


def table(rows):
    return "".join("\t".join(re.sub(r"[\t\r\n]", " ", str(cell)) for cell in row) + "\n" for row in rows)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path, help="directory for generated help files")
    args = parser.parse_args()
    output = args.output.resolve()
    output.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(prefix="desktop-help-", dir=output.parent) as temporary:
        stage = Path(temporary)
        write_tree(stage)
        manifest = output / ".manifest"
        current = sorted(path.relative_to(stage) for path in stage.rglob("*") if path.is_file())
        previous = manifest.read_text(encoding="utf-8").splitlines() if manifest.is_file() else []
        for path in current:
            if re.fullmatch(r"[\w./-]+", path.as_posix(), re.ASCII) is None:
                raise ValueError(f"invalid help path: {path}")
            target = output / path
            target.parent.mkdir(parents=True, exist_ok=True)
            copy2(stage / path, target)
        for name in set(previous) - {path.as_posix() for path in current}:
            path = output / name
            if (not Path(name).is_absolute() and ".." not in Path(name).parts and path.is_file()):
                path.unlink()
        manifest.write_text("".join(f"{path.as_posix()}\n" for path in current), encoding="utf-8")


if __name__ == "__main__":
    main()
