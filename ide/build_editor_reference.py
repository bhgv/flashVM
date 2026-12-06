# Copyright (c) 2026 bhgv
"""Include Markdown and SVG reference material in the paired movie. / Встроить Markdown и SVG в ролик."""

import json
import re
from build_tutorials import action_data, illustration
from editor_reference_data import AVM1_NATIVE_REFERENCES, NATIVE_DOCS, REFERENCE

ROOT = REFERENCE.parents[1]  # Repository holding Markdown sources / корень дерева Markdown.
GUIDES = frozenset({  # Shared concept and provider pages used by the command reference / общие понятия и контракты.
    *AVM1_NATIVE_REFERENCES.values(), *NATIVE_DOCS.values(),
    "ASINC_CANCEL", "ASINC_LOCAL_CHANNEL", "ASINC_ON_DONE", "ASINC_POLL", "ASINC_RUN", "ASINC_TASK",
    "ASINC_VFS", "ASINC_WAIT", "AS_CHANNEL_OPTIONS", "AVM1_DISPLAY_FILTERS", "AVM1_HOST_SERVICES",
    "AVM1_URL", "STANDARD_TEXT", "SWF_AUTHORED_TEXT", "SWF_BUTTON_GRID", "TEXT_FONT_VARIANTS",
    "TEXT_INDENT", "TEXT_INSETS", "TEXT_JUSTIFY", "TEXT_KERNING", "TEXT_LAYOUT",
    "TEXT_SPACING", "TEXT_TABS", "TEXT_UNDERLINE",
})
WORD = re.compile(r"\]\(([^ ):]+)\)")  # Relative repository links / относительные ссылки проекта.


# EN: Preserve local targets and translate source-file links to retrievable GitHub URLs.
# RU: Сохранить местные ссылки, а ссылки на исходники перевести в открываемые адреса GitHub.
def repository_links(page, article):
    def replace(match):
        target = (page.parent / match[1].split("#")[0]).resolve()
        if not target.is_file() or ROOT not in target.parents:
            return match[0]
        name = target.name.removesuffix(".md").removesuffix(".ru")
        if name in GUIDES or target.parent.parent == REFERENCE or target.parent == REFERENCE / "images":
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


# EN: Package each language's reference records independently of the desktop's source tools.
# RU: Встроить справочные записи каждого языка отдельно от средств редактирования.
def editor_help_sources(work):
    articles = {}
    for locale in ("en", "ru"):
        for page in sorted((REFERENCE / locale).glob("*.md")):
            articles[locale + ":" + page.stem] = reference_article(page)
    guide_index = [[], []]
    for name in sorted(GUIDES):
        for language, suffix in enumerate((".md", ".ru.md")):
            page = ROOT / "flashVM/doc" / (name + suffix)
            if page.is_file():
                article = reference_article(page)
                articles["source:" + page.name] = article
                title = article.splitlines()[0].removeprefix("# ")
                guide_index[language].append(title + "\t" + page.name + "\n")
    for sequence, (key, article) in enumerate(articles.items()):
        for start in range(0, len(article), 2850):
            path = work / f"editor-help-{sequence}-{start}.as"
            index = f"desktopCodeHelpDocs[{json.dumps(key)}]"
            prefix = f"{index} + " if start else ""
            value = action_data(article[start:start + 2850])
            path.write_text(f"{index} = {prefix}{value};\n", encoding="utf-8")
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
