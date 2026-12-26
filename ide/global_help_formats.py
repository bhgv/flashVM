# Copyright (c) 2026 bhgv
"""Offline documentation adapters / Преобразование форматов справки."""
from html.parser import HTMLParser
import json
import csv
from pathlib import Path
import re
import hashlib

TEXT_NAMES = re.compile(r"^(readme|license|licence|copying|install|news|authors|changes|changelog|faq|notice)(?:[-_.].*)?$", re.I)
TEXT_EXTRA = {"defs.txt", "shortcuts.txt", "exported-paths.txt", "ofl.txt",
              "ftl.txt", "gplv2.txt"}
FORMATS = {".md", ".markdown", ".rst", ".html", ".htm", ".pdf", ".chm"}
MAN = {".1", ".2", ".3", ".4", ".5", ".6", ".7", ".8", ".9", ".man"}


# EN/RU: Include prose documentation, not build scripts, protocol fixtures or data tables.
# Включить документацию, а не сценарии сборки, тестовые данные и таблицы данных.
def is_document(path):
    name = path.name.lower()
    suffix = path.suffix.lower()
    if suffix == ".csv" and "doc" in path.parts:
        return True
    if suffix == ".jsonl" and "docs" in path.parts and "inventory" in path.parts:
        return True
    if "docs" in path.parts and "freetype" in path.parts and (
            not suffix and (path.name.isupper() or name == "release") or
            name.startswith(("install.", "changelog."))):
        return True
    if suffix in FORMATS or name in TEXT_EXTRA:
        return True
    if TEXT_NAMES.fullmatch(name) and suffix not in {".c", ".h", ".sh", ".py", ".am", ".in", ".cmake", ".swf", ".png", ".svg", ".pdf", ".chm", ".as", ".as3", ".dis"}:
        return suffix in {"", ".txt", ".1", ".2", ".0", ".old", ".git", ".contrib", ".examples", ".bhgv", ".freetype"} or "." not in name
    if suffix in MAN:
        return True
    if suffix == ".txt":
        return "docs" in path.parts or "doc" in path.parts or (
            "upstream" in path.parts and ("libjpeg" in path.parts or
            "libpng" in path.parts or "zlib" in path.parts))
    return False


# EN/RU: Convert inert HTML, preserving text links, headings, lists and code.
# Преобразовать безопасный HTML, сохранив ссылки, заголовки, списки и код.
class HtmlDoc(HTMLParser):
    def __init__(self):
        super().__init__(convert_charrefs=True)
        self.parts = []
        self.skip = 0
        self.pre = False
        self.links = []

    # EN/RU: Ignore executable and styling content / Игнорировать код страницы и стили.
    def handle_starttag(self, tag, attrs):
        if tag in {"script", "style", "head"}:
            self.skip += 1
        if self.skip:
            return
        attrs = dict(attrs)
        if re.fullmatch(r"h[1-6]", tag):
            self.parts.append("\n\n" + "#" * int(tag[1]) + " ")
        elif tag in {"p", "div", "section", "tr", "ul", "ol", "dl", "dt", "dd"}:
            self.parts.append("\n\n")
        elif tag == "li":
            self.parts.append("\n- ")
        elif tag == "br":
            self.parts.append("\n")
        elif tag in {"td", "th"}:
            self.parts.append(" | ")
        elif tag == "pre":
            self.pre = True
            self.parts.append("\n\n```\n")
        elif tag == "a":
            href = attrs.get("href", "")
            self.links.append(href)
            if href:
                self.parts.append("[")
        elif tag == "img":
            self.parts.append(attrs.get("alt", ""))

    # EN/RU: Close Markdown constructs / Закрыть конструкции Markdown.
    def handle_endtag(self, tag):
        if tag in {"script", "style", "head"}:
            self.skip = max(0, self.skip - 1)
            return
        if self.skip:
            return
        if tag == "pre":
            self.pre = False
            self.parts.append("\n```\n\n")
        elif tag == "a" and self.links:
            href = self.links.pop()
            if href:
                self.parts.append("](" + href.replace(" ", "%20") + ")")
        elif tag in {"p", "div", "li", "tr", "dd"} or re.fullmatch(r"h[1-6]", tag):
            self.parts.append("\n")

    # EN/RU: Decode prose without collapsing code indentation.
    # Декодировать текст, не уничтожая отступы кода.
    def handle_data(self, data):
        if not self.skip:
            self.parts.append(data if self.pre else re.sub(r"\s+", " ", data))


# EN/RU: Extract a deterministic HTML reading view / Создать воспроизводимое представление HTML.
def html_markdown(text, title):
    parser = HtmlDoc()
    parser.feed(text)
    result = "".join(parser.parts)
    return "# " + title + "\n\n" + re.sub(r"\n[ \t]*\n(?:[ \t]*\n)+", "\n\n", result).strip() + "\n"


# EN/RU: Read original formats, using revision-bound offline projections for binary books.
# Читать исходные форматы, используя привязанные к версии проекции двоичных книг.
def read_document(root, path):
    relative = path.relative_to(root).as_posix()
    suffix = path.suffix.lower()
    if suffix in {".pdf", ".chm"}:
        projections = root / "ide" / "help-projections"
        name = hashlib.sha256(relative.encode()).hexdigest()[:20] + ".json"
        data = json.loads((projections / name).read_text(encoding="utf-8"))
        if data["source"] != relative or data["sha256"] != hashlib.sha256(path.read_bytes()).hexdigest():
            raise ValueError("stale binary help projection: " + relative)
        return data["text"]
    text = path.read_text(encoding="utf-8-sig", errors="replace")
    if suffix in {".html", ".htm"}:
        return html_markdown(text, path.stem)
    if suffix == ".csv":
        rows = list(csv.reader(text.splitlines()))
        if not rows:
            return "# " + path.name
        table = ["| " + " | ".join(row) + " |" for row in rows]
        table.insert(1, "| " + " | ".join("---" for _ in rows[0]) + " |")
        return "# " + path.name + "\n\n## English\n\n## Русский\n\n" + "\n".join(table)
    if suffix == ".jsonl":
        return inventory_markdown(text, path.name)
    if suffix in MAN:
        # Keep the original roff source and directives visible; never execute them.
        return "# " + path.name + "\n\n" + text
    if suffix not in {".md", ".markdown", ".rst"}:
        return "# " + path.name + "\n\n" + text
    return text


# EN/RU: Render the existing bilingual function records without regenerating declarations.
# Вывести существующие двуязычные записи функций без перегенерации объявлений.
def inventory_markdown(text, title):
    entries = [json.loads(line) for line in text.splitlines() if line.strip()]
    result = ["# " + title]
    for index, language in enumerate(("English", "Русский")):
        result.append("## " + language)
        for record in entries:
            result.append("### " + record["name"])
            result.append("`" + record["syntax"] + "`")
            result.append(record["purpose"][index])
            for parameter in record["parameters"]:
                result.append("- `" + parameter["declaration"] + "`: " + parameter["descriptions"][index])
            result.append(("Returns: " if index == 0 else "Результат: ") + record["returns"][index])
            result.append("Source / Источник: `" + record["source"] + ":" + str(record["line"]) + "`")
    return "\n\n".join(result) + "\n"
