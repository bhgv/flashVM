# Copyright (c) 2026 bhgv
"""Prepare the external Markdown reference. / Подготовить внешние статьи Markdown."""

import re
from as3_reference_api import declarations
from build_global_help import global_link
from editor_reference_data import AVM1_NATIVE_REFERENCES, NATIVE_DOCS, REFERENCE, guide_map

ROOT = REFERENCE.parents[1]  # Repository holding Markdown sources / корень дерева Markdown.
IDE_GUIDES = frozenset({"MOVIECLIP-AUTHORING"})  # IDE guide names / имена руководств IDE.
GUIDES = frozenset({  # Shared concept and provider pages used by the command reference / общие понятия и контракты.
    *AVM1_NATIVE_REFERENCES.values(), *NATIVE_DOCS.values(), *guide_map().values(),
    *(record.guide for record in declarations().values() if record.guide),
    "ARRAY_LEGACY_SORT_COERCION", "ARRAY_LEGACY_SORT_COPYBACK", "ARRAY_LEGACY_SORT_ORDER",
    "ASINC_CANCEL", "ASINC_LOCAL_CHANNEL", "ASINC_ON_DONE", "ASINC_POLL", "ASINC_RUN", "ASINC_TASK",
    "ASINC_VFS", "ASINC_WAIT", "AS_CHANNEL_OPTIONS", "AVM1_DISPLAY_FILTERS", "AVM1_HOST_SERVICES",
    "AVM1_URL", "CLIP_POINT_SERVICE", "CLIP_POINTER", "FILE_CHANNELS", "FOCAL_GRADIENTS", "GRADIENT_STROKES",
    "MOVIECLIP_PATHS", "MOVIECLIP_TICKS", "ROUND_CURVE_BOUNDS", "SCRIPT_STROKE_STYLES", "STAGE_QUALITY",
    "SELECTION", "STANDARD_TEXT", "STRING_LEGACY_LENGTH", "STRING_LEGACY_VALUE", "STYX_RPC_HOST_INPUT", "STYX_VFS_DIR_REWIND",
    "SWF_AUTHORED_TEXT", "SWF_BUTTON_GRID", "SWF_HISTORY", "TEXT_FONT_VARIANTS",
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
        if name in GUIDES or name in IDE_GUIDES:
            return match[0]
        fragment = match[1].partition("#")[2]
        if fragment:
            fragment = "#" + fragment
        if page.parent == ROOT / "ide":
            if target.parent == ROOT / "ide/tutorials":
                return "](../tutorials/" + target.name + fragment + ")"
            if target.parent in (REFERENCE / "en", REFERENCE / "ru"):
                locale = target.parent.name
                return "](../reference/avm1/" + locale + "/" + target.name + fragment + ")"
        if bundled:
            return match[0]
        local = global_link(ROOT, page.relative_to(ROOT).as_posix(), match[1])
        if local:
            return "](" + local + ")"
        return "](https://github.com/bhgv/flashVM/blob/master/" + target.relative_to(ROOT).as_posix() + fragment + ")"
    return WORD.sub(replace, article)


# EN: Read an article and drop generated C symbol indexes already linked in the Markdown source.
# RU: Прочитать статью, исключив автоматически создаваемый указатель символов C.
def reference_article(page):
    article = page.read_text(encoding="utf-8").split("<!-- source-links:start -->", 1)[0].strip()
    return repository_links(page, article)


# EN: Keep the same title distinct across language profiles and locales.
# RU: Различать одинаковые названия статей в разных профилях и локалях.
def language_articles():
    for profile, directory in (("avm1", REFERENCE), ("limbo", REFERENCE / "limbo"),
                               ("as3", REFERENCE / "as3")):
        for locale in ("en", "ru"):
            for page in sorted((directory / locale).rglob("*.md")):
                yield (profile, locale, page.stem), reference_article(page)


# EN: Shared guides remain separate Markdown files, with names matching local links.
# RU: Отдельные файлы руководств Markdown сохраняют имена из местных ссылок.
def guide_articles():
    for name in sorted(GUIDES | IDE_GUIDES):
        directory = ROOT / ("ide" if name in IDE_GUIDES else "flashVM/doc")
        for locale, suffix in (("en", ".md"), ("ru", ".ru.md")):
            page = directory / (name + suffix)
            if page.is_file():
                article = reference_article(page)
                title = re.sub(r"^# ", "", article.splitlines()[0])
                yield locale, page.name, title, article
