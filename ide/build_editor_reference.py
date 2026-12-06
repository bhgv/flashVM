# Copyright (c) 2026 bhgv
"""Include Markdown and SVG reference material in the paired movie. / Встроить Markdown и SVG в ролик."""

import json
import re
from build_tutorials import action_data, illustration
from editor_reference_data import AVM1_NATIVE_REFERENCES, NATIVE_DOCS, REFERENCE, guide_map, reference_chunks

ROOT = REFERENCE.parents[1]  # Repository holding Markdown sources / корень дерева Markdown.
GUIDES = frozenset({  # Shared concept and provider pages used by the command reference / общие понятия и контракты.
    *AVM1_NATIVE_REFERENCES.values(), *NATIVE_DOCS.values(), *guide_map().values(),
    "ARRAY_LEGACY_SORT_COERCION", "ARRAY_LEGACY_SORT_COPYBACK", "ARRAY_LEGACY_SORT_ORDER",
    "ASINC_CANCEL", "ASINC_LOCAL_CHANNEL", "ASINC_ON_DONE", "ASINC_POLL", "ASINC_RUN", "ASINC_TASK",
    "ASINC_VFS", "ASINC_WAIT", "AS_CHANNEL_OPTIONS", "AVM1_DISPLAY_FILTERS", "AVM1_HOST_SERVICES",
    "AVM1_URL", "CLIP_POINT_SERVICE", "CLIP_POINTER", "FILE_CHANNELS", "FOCAL_GRADIENTS", "GRADIENT_STROKES",
    "MOVIECLIP_PATHS", "MOVIECLIP_TICKS", "ROUND_CURVE_BOUNDS", "SCRIPT_STROKE_STYLES", "STAGE_QUALITY",
    "SELECTION", "STANDARD_TEXT", "STRING_LEGACY_LENGTH", "STRING_LEGACY_VALUE", "STYX_RPC_HOST_INPUT", "STYX_VFS_DIR_REWIND",
    "SWF_AUTHORED_TEXT", "SWF_BUTTON_GRID", "TEXT_FONT_VARIANTS",
    "TEXT_INDENT", "TEXT_INSETS", "TEXT_JUSTIFY", "TEXT_KERNING", "TEXT_LAYOUT",
    "TEXT_SCROLL_EVENTS", "TEXT_SPACING", "TEXT_TABS", "TEXT_UNDERLINE",
})
WORD = re.compile(r"\]\(([^ ):]+)\)")  # Relative repository links / относительные ссылки проекта.


# EN: Preserve local targets and translate source-file links to retrievable GitHub URLs.
# RU: Сохранить местные ссылки, а ссылки на исходники перевести в открываемые адреса GitHub.
def repository_links(page, article):
    # EN: Keep an offline reference link or return the corresponding repository URL.
    # RU: Оставить автономную ссылку либо вернуть её адрес в репозитории.
    def replace(match):
        target = (page.parent / match[1].split("#")[0]).resolve()
        if not target.is_file() or ROOT not in target.parents:
            return match[0]
        name = target.stem
        if name.endswith(".ru"):
            name = name[:-3]
        bundled = REFERENCE in target.parents and (
            target.parent == REFERENCE / "images"
            or any(parent.name in {"en", "ru"} for parent in target.relative_to(REFERENCE).parents)
        )
        if name in GUIDES or bundled:
            return match[0]
        fragment = match[1].partition("#")[2]
        if fragment:
            fragment = "#" + fragment
        return "](https://github.com/bhgv/flashVM/blob/master/" + target.relative_to(ROOT).as_posix() + fragment + ")"
    return WORD.sub(replace, article)


# EN: Read an article and drop generated C symbol indexes already linked in the Markdown source.
# RU: Прочитать статью, исключив автоматически создаваемый указатель символов C.
def reference_article(page):
    article = page.read_text(encoding="utf-8").split("<!-- source-links:start -->", 1)[0].strip()
    return repository_links(page, article)


# EN: Package per-operation explanations and runnable examples independently of provider guides.
# RU: Встроить пояснения операций и запускаемые примеры отдельно от общих руководств.
def reference_details(work):
    rows = (REFERENCE / "math.tsv").read_text(encoding="utf-8").splitlines()
    statements = []
    for row in rows:
        if not row or row.startswith("#"):
            continue
        name, english, russian, example = row.split("\t")
        for language, explanation in (("en", english), ("ru", russian)):
            heading = "Пример" if language == "ru" else "Example"
            sample = f"## {heading}\n\n```actionscript\ntrace({example});\n```\n\n"
            details = action_data([explanation, sample])
            key = json.dumps(f"avm1:{language}:{name}")
            statements.append(f"desktopReferenceDetails[{key}] = {details};")
    for start in range(0, len(statements), 6):
        module = work / f"editor-help-details-{start}.as"
        module.write_text("\n".join(statements[start:start + 6]) + "\n", encoding="utf-8")
        yield module


# EN: Read articles by language profile and locale, allowing the same title in different languages.
# RU: Читать статьи по профилю и локали, допуская одинаковые имена в разных языках.
def language_articles():
    for profile, directory in (("avm1", REFERENCE), ("limbo", REFERENCE / "limbo"),
                               ("as3", REFERENCE / "as3")):
        for locale in ("en", "ru"):
            for page in sorted((directory / locale).rglob("*.md")):
                yield f"{profile}:{locale}:{page.stem}", reference_article(page)


# EN: Package each language's reference records independently of the desktop's source tools.
# RU: Встроить справочные записи каждого языка отдельно от средств редактирования.
def editor_help_sources(work):
    yield from reference_details(work)
    articles = dict(language_articles())
    guide_index = [[], []]
    for name in sorted(GUIDES):
        for language, suffix in enumerate((".md", ".ru.md")):
            page = ROOT / "flashVM/doc" / (name + suffix)
            if page.is_file():
                article = reference_article(page)
                articles["source:" + page.name] = article
                title = article.splitlines()[0]
                if title.startswith("# "):
                    title = title[2:]
                guide_index[language].append(title + "\t" + page.name + "\n")
    sequence = 0
    statements = []
    size = 0
    for key, article in articles.items():
        for start, section in enumerate(reference_chunks(article, limit=7000)):
            index = f"desktopCodeHelpDocs[{json.dumps(key)}]"
            prefix = f"{index} + " if start else ""
            statement = f"{index} = {prefix}{action_data(section)};\n"
            length = len(statement.encode("utf-8"))
            if statements and size + length > 8500:
                path = work / f"editor-help-{sequence}.as"
                path.write_text("".join(statements), encoding="utf-8")
                yield path
                sequence += 1
                statements = []
                size = 0
            statements.append(statement)
            size += length
    if statements:
        path = work / f"editor-help-{sequence}.as"
        path.write_text("".join(statements), encoding="utf-8")
        yield path
    for language, rows in enumerate(guide_index):
        records = "".join(rows)
        for start in range(0, len(records), 2850):
            module = work / f"editor-help-index-{language}-{start}.as"
            target = f"desktopReferenceGuides[{language}]"
            prefix = f"{target} + " if start else ""
            module.write_text(f"{target} = {prefix}{action_data(records[start:start + 2850])};\n",
                              encoding="utf-8")
            yield module
    for sequence, path in enumerate(sorted((REFERENCE / "images").glob("*.svg"))):
        module = work / f"editor-help-image-{sequence}.as"
        module.write_text(f"desktopCodeHelpImages[{json.dumps(path.name)}] = {action_data(illustration(path))};\n",
                          encoding="utf-8")
        yield module
