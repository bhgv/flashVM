# Copyright (c) 2026 bhgv
"""Build a collision-free bilingual documentation tree from repository sources.
Собрать двуязычное дерево всей документации из исходников репозитория."""

import argparse
from collections import defaultdict
from functools import lru_cache
import hashlib
import os
from pathlib import Path
import re
from urllib.parse import unquote, urlsplit
from global_help_formats import is_document, read_document
from global_help_locales import bilingual_sections, digest, translations, structurally_valid

ROOT = Path(__file__).resolve().parents[1]
# EN/RU: Stable component IDs and localized section titles / устойчивые ID и названия разделов.
COMPONENTS = {
    "workspace": ("Workspace and installation", "Проект и установка"),
    "docs": ("Project documentation and releases", "Документация проекта и релизы"),
    "flashVM": ("FlashVM player and API", "Плеер и API FlashVM"),
    "disVM": ("DisVM and Limbo runtime", "DisVM и среда Limbo"),
    "ide": ("DesktopIDE and language reference", "DesktopIDE и справка языков"),
    "compiler": ("Language compilers", "Компиляторы языков"),
    "fir": ("FIR intermediate representation", "Промежуточное представление FIR"),
    "linker": ("SWF linker", "Линкер SWF"),
    "lib": ("Standalone libraries", "Самостоятельные библиотеки"),
    "common": ("Shared infrastructure", "Общая инфраструктура"),
    "examples": ("Workspace examples", "Примеры проекта"),
    "remote_phy": ("Remote PHY", "Удалённый PHY"),
    "toolchains": ("Toolchains", "Инструментарий сборки"),
    "tools": ("Development tools", "Инструменты разработки"),
    "external": ("External dependency integration", "Интеграция внешних зависимостей"),
}
SKIP = {".git", "__pycache__", "CMakeFiles", "node_modules", ".venv", "out", "build"}
LINK = re.compile(r"(!?)\[([^\]\n]*)\]\((<?[^)\n]+>?)\)")
REFERENCE = re.compile(r"^\s*\[([^\]]+)\]:\s*(\S+)", re.M)
REFERENCE_USE = re.compile(r"(!?)\[([^\]\n]+)\]\[([^\]\n]*)\]")
HEADER = re.compile(r"^#{1,6}\s+(.+?)\s*#*\s*$", re.M)
MAX_SHARD = 2 * 1024 * 1024  # EN/RU: Bound each VFS read / лимит одного чтения VFS.
REPOSITORY = "https://github.com/bhgv/flashVM/blob/master/"


# EN: Enumerate source Markdown; do not traverse fetched external submodules or build products.
# RU: Перечислить исходные Markdown, не обходя загруженные подмодули и результаты сборки.
def source_documents(root=ROOT):
    files = [path for path in root.iterdir() if path.is_file() and is_document(path)]
    for component in COMPONENTS:
        if component == "workspace":
            continue
        directory = root / component
        if directory.is_dir():
            for current, dirs, names in os.walk(directory):
                dirs[:] = sorted(name for name in dirs if name not in SKIP and not name.startswith(".")
                                 and not (component == "external" and name == "upstream")
                                 and name not in {"help-projections", "localizations"})
                for name in names:
                    path = Path(current) / name
                    if not path.is_symlink() and is_document(path):
                        files.append(path)
    return sorted(set(files))


# EN: Match language suffixes/directories; preserve exceptional historical README names.
# RU: Сопоставить языковые суффиксы и каталоги; учесть старые имена README.
def identity(relative, body):
    parts = relative.split("/")
    locale = None
    for at, part in enumerate(parts[:-1]):
        if part in {"en", "ru"}:
            locale = part
            del parts[at]
            break
    match = re.search(r"\.(ru|en)(?=\.[^.]+$)", parts[-1], re.I)
    if match:
        locale = match[1].lower()
        parts[-1] = parts[-1][:match.start()] + parts[-1][match.end():]
    if relative == "README-FIRSTSTEPS.md":
        locale = "ru"
    if locale is None:
        letters = re.findall(r"[A-Za-zА-Яа-яЁё]", body[:3000])
        russian = sum("А" <= char <= "я" or char in "Ёё" for char in letters)
        locale = "ru" if russian > len(letters) / 3 else "en"
    return "/".join(parts), locale


# EN: Produce safe, stable VFS IDs without case/Unicode/filename collisions.
# RU: Создать безопасные устойчивые ID VFS без коллизий имён и языков.
def slug_id(key):
    label = re.sub(r"[^A-Za-z0-9_-]+", "-", key).strip("-")[:96]
    return label + "-" + hashlib.sha256(key.encode()).hexdigest()[:16]


# EN: Return one logical document per language pair and a reverse source-path index.
# RU: Вернуть логическую статью на пару языков и обратный указатель исходных путей.
@lru_cache(maxsize=2)
def inventory(root=ROOT):
    pairs = {}
    paths = {}
    for path in source_documents(root):
        relative = path.relative_to(root).as_posix()
        body = read_document(root, path)
        key, locale = identity(relative, body)
        if locale in pairs.get(key, {}):
            # A second source with the same locale must remain reachable independently.
            key = relative + "~" + locale
        item = pairs.setdefault(key, {})
        item[locale] = (relative, body)
        paths[relative] = (key, locale)
    return pairs, paths


# EN: Build the logical reader path; only ASCII checked by the existing help service is used.
# RU: Построить логический путь ридера из ASCII, принимаемого службой справки.
def reader_path(key, locale):
    return "global/" + locale + "/" + slug_id(key) + ".md"


# EN: Resolve an authored document URL or relative link within the repository, preserving fragments.
# RU: Разрешить адрес или относительную ссылку внутри репозитория, сохранив якорь.
def resolve_link(root, source, address):
    address = address.strip("<>")
    if address.startswith(REPOSITORY):
        address = address[len(REPOSITORY):]
        base = root
    else:
        base = (root / source).parent
    try:
        url = urlsplit(address)
    except ValueError:
        return None
    if url.scheme or url.netloc or not url.path:
        return None
    target = (base / unquote(url.path)).resolve()
    if not target.is_file() or root not in target.parents:
        return None
    fragment = "#" + url.fragment if url.fragment else ""
    return target.relative_to(root).as_posix(), fragment


# EN: Map a repository document to its exact localized article; leave non-doc resources alone.
# RU: Сопоставить документ с точной языковой статьёй; не менять другие ресурсы.
def global_link(root, source, address):
    resolved = resolve_link(root, source, address)
    if resolved is None:
        return None
    target, fragment = resolved
    entry = inventory(root)[1].get(target)
    return reader_path(*entry) + fragment if entry else None


# EN: Keep authored titles, use path names when the source has no Markdown heading.
# RU: Сохранить исходные заголовки, иначе использовать имя исходного файла.
def title_for(relative, body):
    first = HEADER.search(body)
    title = first[1] if first else Path(relative).stem
    return title.replace("[", "(").replace("]", ")").replace("\t", " ").strip()[:180]


# EN: Convert relative and reference-style doc links, without rewriting fenced examples.
# RU: Преобразовать относительные и ссылочные адреса, не меняя примеры в блоках кода.
def rewrite(root, source, text, figure_link):
    references = {match[1].casefold(): match[2] for match in REFERENCE.finditer(text)}
    code = False
    output = []

    # EN: Resolve one inline link; figures are retained when supported by the IDE renderer.
    # RU: Разрешить одну ссылку; сохранить рисунок, если его поддерживает ридер.
    def replace(match):
        image, label, address = match.groups()
        address = address.strip()
        if address.startswith("<") and ">" in address:
            address = address[1:address.index(">")]
        else:
            address = re.split(r'\s+["\x27]', address, maxsplit=1)[0]
        target = global_link(root, source, address)
        if target:
            return f"[{label}]({target})"
        resolved = resolve_link(root, source, address)
        if resolved:
            relative, fragment = resolved
            if image and relative.endswith(".svg"):
                drawing = figure_link(relative)
                if drawing:
                    return f"![{label}]({drawing})"
            return f"[{label or relative}]({REPOSITORY}{relative}{fragment})"
        return match[0] if not image else f"[{label or address}]({address})"

    for line in text.splitlines():
        if line.lstrip().startswith(("\x60\x60\x60", "~~~")):
            code = not code
        if not code and not line.startswith(("    ", "\t")):
            line = REFERENCE_USE.sub(lambda match: f"{match[1]}[{match[2]}]({references.get((match[3] or match[2]).casefold(), '')})"
                                     if (match[3] or match[2]).casefold() in references else match[0], line)
            line = LINK.sub(replace, line)
        output.append(line)
    return "\n".join(output) + "\n"


# EN: Select the section owning the original source path, independent of language.
# RU: Определить компонент по исходному пути независимо от языка.
def component_for(key):
    first = key.split("/", 1)[0]
    return first if first in COMPONENTS else "workspace"


# EN: Encode one TSV row in the same format as the installed search indexes.
# RU: Закодировать строку TSV в формате штатных индексов.
def row(*fields):
    return "\t".join(re.sub(r"[\r\n\t\v\f\x1c-\x1e\x85\u2028\u2029]", " ", str(field)) for field in fields) + "\n"


# EN: Prefer the already packaged API/lesson page when it owns this exact source.
# RU: Использовать штатную статью API/урока, если она соответствует этому исходнику.
def search_target(relative, locale, path, known):
    parts = relative.split("/")
    leaf = parts[-1]
    candidates = []
    if parts[:2] == ["ide", "reference"]:
        profile = parts[2] if parts[2] in {"limbo", "as3"} else "avm1"
        candidates.append(f"reference/{profile}/{locale}/{leaf}")
    if parts[:2] == ["ide", "tutorials"]:
        candidates.append("tutorials/" + leaf)
    if parts[:2] == ["flashVM", "doc"] or parts[0] == "ide":
        candidates.append("guides/" + leaf)
    return next((candidate for candidate in candidates if candidate in known), path)


# EN: Generate a directory TOC for each group; never flatten thousands of entries into a page.
# RU: Создать оглавление каталогов по компоненту; не сваливать тысячи статей в один список.
def write_component(write, group, items, locale):
    lang = locale == "ru"
    root_path = "global/" + locale + "/index-" + group + ".md"
    directories = defaultdict(list)
    children = defaultdict(set)
    for key, titles in items:
        parts = key.split("/")[:-1]
        if group != "workspace":
            parts = parts[1:]
        parent = ""
        for part in parts:
            child = parent + "/" + part if parent else part
            children[parent].add(child)
            parent = child
        directories[parent].append((key, titles[locale]))

    # EN: Resolve one directory key to its stable logical Markdown page.
    # RU: Сопоставить каталог с устойчивым логическим путём страницы.
    def address(directory):
        if not directory:
            return root_path
        return "global/" + locale + "/toc-" + slug_id(group + "/" + directory) + ".md"

    for directory in sorted(set(directories) | set(children)):
        title = COMPONENTS[group][lang] + (" / " + directory if directory else "")
        article = "# " + title + "\n\n"
        article += ("[Оглавление]" if lang else "[Contents]") + f"(global/{locale}/index.md)\n\n"
        if directory:
            parent = directory.rpartition("/")[0]
            article += ("[Выше]" if lang else "[Up]") + f"({address(parent)})\n\n"
        for child in sorted(children[directory]):
            article += f"- [{child.rsplit('/', 1)[-1]}/]({address(child)})\n"
        for key, title in directories[directory]:
            article += f"- [{title}]({reader_path(key, locale)}) — `{key}`\n"
        write(address(directory), article, "global-" + group.lower())


# EN: Pack complete UTF-8 rows into bounded files and preserve catalog order.
# RU: Уложить целые строки UTF-8 в файлы ограниченного размера в порядке каталога.
def write_search_parts(write, prefix, rows):
    names = []
    current = []
    size = 0

    # EN: Publish one nonempty part through the original help volume owner.
    # RU: Передать непустую часть штатному владельцу тома справки.
    def emit():
        name = f"search/{prefix}-{len(names):03d}.tsv"
        write(name, "".join(current), "global-search")
        names.append(name)

    for line in rows:
        length = len(line.encode("utf-8"))
        if length > MAX_SHARD:
            raise ValueError("global search row exceeds VFS shard bound")
        if current and size + length > MAX_SHARD:
            emit()
            current, size = [], 0
        current.append(line)
        size += length
    if current:
        emit()
    return names


# EN: Build offline pages, bilingual TOCs and byte-bounded full-text search shards.
# RU: Собрать автономные статьи, двуязычные оглавления и ограниченные по размеру индексы.
def write_global(write, write_figure, known=(), root=ROOT, editable=None):
    pairs, paths = inventory(root)
    localized = translations(root)
    identical = {(locale, sha): text for (_, locale, sha), text in localized.items()}
    figures = {}

    # EN: Package a supported diagram once; retain a source URL for unsupported formats.
    # RU: Упаковать поддерживаемую схему один раз; иначе сохранить адрес исходника.
    def figure_link(relative):
        if relative not in figures:
            target = "global/images/" + slug_id(relative) + ".svg"
            figures[relative] = write_figure(root / relative, target)
        return figures[relative]

    sections = defaultdict(list)
    searches = {"en": [], "ru": []}
    compact = {"en": [], "ru": []}
    records = []
    for key, sources in sorted(pairs.items()):
        group = component_for(key)
        volume = "global-" + group.lower()
        titles = {}
        for locale in ("en", "ru"):
            alternate = "ru" if locale == "en" else "en"
            original = locale if locale in sources else alternate
            relative, body = sources[original]
            provenance = ""
            if original != locale:
                translated = localized.get((relative, locale, digest(body)), identical.get((locale, digest(body))))
                if translated is not None and structurally_valid(body, translated):
                    body = translated
                    original = locale
                    provenance = ("Machine translation; verify technical wording against source." if locale == "en" else
                                  "Машинный перевод; технические формулировки сверяйте с оригиналом.")
                elif bilingual_sections(body):
                    original = locale
                    provenance = ("Bilingual original; both authored sections are retained." if locale == "en" else
                                  "Двуязычный оригинал; сохранены оба авторских раздела.")
            title = title_for(relative, body)
            titles[locale] = title
            path = reader_path(key, locale)
            intro = ("[Contents](global/en/index.md)" if locale == "en" else "[Оглавление](global/ru/index.md)")
            intro += " · " + ("[English](global/en/" if locale == "ru" else "[Русский](global/ru/") + slug_id(key) + ".md)"
            intro += " · [" + COMPONENTS[group][locale == "ru"] + "](global/" + locale + "/index-" + group + ".md)"
            notice = provenance
            if original != locale:
                notice = ("Translation unavailable; original Russian follows." if locale == "en" else
                          "Перевод отсутствует; ниже английский оригинал.")
            article = "# " + title + "\n\n" + intro + "\n\n"
            article += "Source / Источник: `" + relative + "`\n\n" + (notice + "\n\n" if notice else "")
            article += rewrite(root, relative, body, figure_link)
            if editable is not None:
                profile = "as3" if "/as3/" in relative else "limbo" if "/limbo/" in relative else ""
                article = editable.article(article, locale, profile, relative)
            write(path, article, volume)
            description = relative + " " + " ".join(HEADER.findall(body))
            search_path = search_target(relative, locale, path, known) if original == locale and not provenance else path
            searches[locale].append(row(title, search_path, description, body.lower()))
            # The legacy AVM1 live suggestions are intentionally compact; AS3 searches every byte.
            compact[locale].append(row(title, path, 3, (description + " " + body[:768]).lower()))
            records.append(row(relative, key, locale, original, path))
        sections[group].append((key, titles))
    for locale in ("en", "ru"):
        lang = locale == "ru"
        index = "# " + ("Глобальная справка FlashVM" if lang else "FlashVM global help") + "\n\n"
        index += ("[English](global/en/index.md)" if lang else "[Русский](global/ru/index.md)") + "\n\n"
        index += ("Все документы проекта по компонентам. Страницы без перевода явно помечены.\n\n" if lang else
                  "All repository documentation by component. Pages without a translation are explicitly marked.\n\n")
        for group, names in COMPONENTS.items():
            items = sections[group]
            if not items:
                continue
            index += f"- [{names[lang]} ({len(items)})](global/{locale}/index-{group}.md)\n"
            write_component(write, group, items, locale)
        write(f"global/{locale}/index.md", index, "global-reference")
        names = write_search_parts(write, "global-" + locale, searches[locale])
        # EN: The AS3 reader can show title hits before scanning the full texts.
        # RU: Ридер AS3 может показать заголовки до обхода полных текстов.
        titles = (row(*line.split("\t", 2)[:2], "", "") for line in searches[locale])
        early = write_search_parts(write, "titles-" + locale, titles)
        write(f"search/quick-{locale}.tsv", "\n".join(early + names) + "\n")
        write(f"search/global-{locale}.tsv", "\n".join(names) + "\n")
        write(f"index/global-{locale}.tsv", "".join(compact[locale]))
    write("global/sources.tsv", "".join(records), "global-reference")
    return [(group, COMPONENTS[group], len(sections[group])) for group in COMPONENTS if sections[group]]


# EN: Emit exact build inputs for CMake without requiring Git in a source distribution.
# RU: Вывести точные зависимости CMake, не требуя Git в архиве исходников.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--dependencies", action="store_true", required=True)
    parser.parse_args()
    for path in source_documents():
        print(path)
    for directory in ("localizations", "help-projections"):
        for path in sorted((ROOT / "ide" / directory).glob("*")):
            if path.is_file():
                print(path)
    for name in ("global_help_formats.py", "global_help_locales.py"):
        print(ROOT / "ide" / name)


if __name__ == "__main__":
    main()
