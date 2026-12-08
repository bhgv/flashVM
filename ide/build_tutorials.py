# Copyright (c) 2026 bhgv
# EN: Compile checked bilingual Markdown lessons and local SVG diagrams for the paired IDE.
# RU: Собрать проверенные уроки Markdown и локальные схемы SVG для парной IDE.

import json
from pathlib import Path
import re
import xml.etree.ElementTree as ET

TUTORIALS = Path(__file__).resolve().with_name("tutorials")  # EN/RU: Source directory / каталог уроков.
SVG = "{http://www.w3.org/2000/svg}"  # EN/RU: SVG namespace / пространство имён SVG.
IMAGE = re.compile(r"!\[([^\]]+)\]\(images/([\w-]+\.svg)\)")  # One bundled illustration / одна схема.
PATH_WORD = re.compile(r"[MLQCZ]|-?[0-9]+(?:\.[0-9]+)?")  # Absolute illustrated geometry / абсолютная геометрия.
PATH_VERB = {"M": (0, 2), "L": (1, 2), "Q": (2, 4), "C": (3, 6), "Z": (4, 0)}


# EN: Decode the subset used by the bundled diagrams into existing MovieClip replay commands.
# RU: Преобразовать подмножество схем в существующие команды MovieClip.
def path_commands(data, limit=1024):
    words = PATH_WORD.findall(data)
    if PATH_WORD.sub("", data).strip(" ,\t\n"):
        raise ValueError(f"unsupported SVG path {data!r}")
    commands = []
    at = 0
    while at < len(words):
        verb, count = PATH_VERB[words[at]]
        args = words[at + 1:at + 1 + count]
        if len(args) != count:
            raise ValueError(f"incomplete SVG path {data!r}")
        values = [float(part) for part in args]
        if any(abs(value) > limit for value in values):
            raise ValueError(f"out-of-range diagram path {data!r}")
        if count > 2:
            args = args[-2:] + args[:-2]
        commands.extend((str(verb), *(args or ("0", "0"))))
        at += count + 1
    return ",".join(commands)


# EN: Convert a literal RGB color to rgb+1, reserving zero for no paint.
# RU: Преобразовать RGB в rgb+1, оставив ноль для отсутствия краски.
def color(value):
    if value == "none":
        return 0
    if re.fullmatch(r"#[a-fA-F0-9]{6}", value) is None:
        raise ValueError(f"unsupported diagram color {value!r}")
    return int(value[1:], 16) + 1


# EN: Read a local diagram; emit path and label rows with natural dimensions.
# RU: Прочитать локальную схему и выдать контуры, подписи и её размеры.
def illustration(path):
    root = ET.parse(path).getroot()
    x, y, width, height = map(int, root.attrib["viewBox"].split())
    if root.tag != SVG + "svg" or x or y or not 1 <= width <= 1024 or not 1 <= height <= 768:
        raise ValueError(f"invalid diagram size: {path}")
    rows = []
    for item in root:
        if item.tag == SVG + "path":
            fill = color(item.get("fill", "none"))
            stroke = color(item.get("stroke", "none"))
            line = int(item.get("stroke-width", 1))
            rows.append(["path", fill, stroke, line, path_commands(item.attrib["d"])])
        elif item.tag == SVG + "text":
            rows.append(["text", int(item.attrib["x"]), int(item.attrib["y"]),
                         int(item.attrib["font-size"]), color(item.attrib["fill"]), item.text or ""])
        elif item.tag != SVG + "title":
            raise ValueError(f"unsupported SVG item {item.tag}: {path}")
    if not rows or len(rows) > 96:
        raise ValueError(f"empty or oversized diagram: {path}")
    return [width, height, "\n".join("|".join(map(str, row)) for row in rows)]


# EN: Extract the title, ordered readable blocks and exact local illustration link.
# RU: Выделить заголовок, порядок текстовых блоков и точную ссылку на локальную схему.
def lesson(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    if not lines or not lines[0].startswith("# "):
        raise ValueError(f"missing title: {path}")
    blocks = []
    image = None
    for paragraph in "\n".join(lines[1:]).strip().split("\n\n"):
        text = paragraph.strip()
        if not text or text.startswith("["):
            continue
        picture = IMAGE.fullmatch(text)
        if picture:
            if image is not None:
                raise ValueError(f"duplicate diagram: {path}")
            image = picture.group(2)
            blocks.append(["image", picture.group(1)])
        else:
            clean = text.replace("**", "").replace("`", "")
            blocks.append(["text", clean])
    if image is None or sum(block[0] == "text" for block in blocks) < 2:
        raise ValueError(f"incomplete illustrated lesson: {path}")
    return lines[0][2:], blocks, image


# EN: Validate bilingual lessons and provide enough metadata for the sidebar.
# RU: Проверить двуязычные уроки и выдать метаданные для списка.
def tutorial_sections():
    categories = json.loads((TUTORIALS / "catalog.json").read_text(encoding="utf-8"))
    seen = set()
    for english, russian, keys in categories:
        entries = []
        for key in keys:
            if key in seen or re.fullmatch(r"[a-z0-9-]+", key) is None:
                raise ValueError(f"invalid or repeated lesson ID: {key}")
            seen.add(key)
            en = lesson(TUTORIALS / f"{key}.md")
            ru = lesson(TUTORIALS / f"{key}.ru.md")
            if en[2] != key + ".svg" or en[2] != ru[2]:
                raise ValueError(f"diagram mismatch in {key}")
            entries.append((key, en[0], ru[0]))
        yield english, russian, entries
