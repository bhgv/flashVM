# Copyright (c) 2026 bhgv
"""Package editable source copies attached to help pages.
Упаковать редактируемые копии исходников, связанных со справкой."""

import hashlib
from pathlib import Path
import re
from urllib.parse import unquote
from help_example_projects import discover, package_project, FILE_LIMIT
from help_review_catalog import classify

ROOT = Path(__file__).resolve().parents[1]
REPO = "https://github.com/bhgv/flashVM/blob/master/"
SUFFIXES = {".as1": "as1", ".as2": "as2", ".as3": "as3", ".b": "limbo"}
EXTENSIONS = {"as1": ".as1", "as2": ".as2", "as3": ".as3", "limbo": ".b"}
CAPTIONS = {"as1": "AS1", "as2": "AS2", "as3": "AS3", "limbo": "Limbo"}
FENCE = re.compile(r"^\s*(```|~~~)\s*([\w+-]*)\s*$")
LINK = re.compile(r"(\]\()([^\s()]+)(\))")
EXAMPLE_HEAD = re.compile(r"^\s*#{1,6}\s+.*(?:examples?|пример)", re.I)
SYNTAX_HEAD = re.compile(r"^\s*#{1,6}\s+.*(?:syntax|signature|синтаксис|сигнатур)", re.I)
LIMIT = FILE_LIMIT  # Existing file-service byte budget / бюджет файловой службы.


# EN/RU: Determine language for an explicitly linked source, without assuming all .as files are AS3.
# Определить язык исходника по расширению, контексту и package, не считая все .as файлами AS3.
def source_languages(path, code):
    suffix = path.suffix.lower()
    if suffix in SUFFIXES:
        return (SUFFIXES[suffix],)
    if suffix != ".as":
        return ()
    # EN: Allow author comments between package and its opening brace.
    # RU: Допускать авторские комментарии между package и открывающей скобкой.
    if re.search(r"(?m)^\s*package(?:\s+[\w.]+)?(?:\s|//[^\r\n]*|/\*[\s\S]*?\*/)*\{", code):
        return ("as3",)
    parts = {p.lower() for p in path.parts}
    if "as1" in parts:
        return ("as1",)
    if "as3" in parts or "avm2" in parts:
        return ("as3",)
    if "as2" in parts:
        return ("as2",)
    return ("as1", "as2")


# EN/RU: Infer the required document basename from a complete source, preserving linked filenames.
# Определить имя документа полного исходника, сохранив имя связанного файла.
def draft_name(language, source, name):
    stem = Path(name).stem if name else "HelpExample"
    if not name and language == "as3":
        match = re.search(r"\bpublic\s+(?:final\s+|dynamic\s+)?class\s+(\w+)", source)
        if match:
            stem = match[1]
    if not name and language == "limbo":
        match = re.search(r"\bimplement\s+(\w+)\s*;", source)
        if match:
            stem = match[1]
    stem = re.sub(r"[^A-Za-z0-9_-]", "_", stem)[:80] or "HelpExample"
    return stem + EXTENSIONS[language]


# EN/RU: Select language-specific fenced examples; syntax declarations are not executable examples.
# Выбрать блоки кода нужного языка; синтаксические объявления не являются примерами.
def fence_languages(tag, profile):
    tag = tag.lower()
    if tag in CAPTIONS:
        return (tag,)
    if tag == "actionscript2":
        return ("as2",)
    if tag in {"actionscript", "as"}:
        if profile == "as3":
            return ("as3",)
        return ("as1", "as2")
    if tag == "actionscript3":
        return ("as3",)
    if tag == "actionscript1":
        return ("as1",)
    return ()


class EditableExamples:
    """EN/RU: Deduplicate installed immutable sources and localized previews / исключить дубликаты."""

    # EN/RU: Use the packager's checked writer and track source dependencies.
    # Использовать проверенную запись упаковщика и учитывать зависимости исходников.
    def __init__(self, write, root=ROOT):
        self.write = write
        self.root = root
        self.entries = {}
        self.projects = {}
        self.dependencies = set()
        self.review = {}

    # EN/RU: Package a bounded source plus two preview pages; return its exact locale path.
    # Упаковать ограниченный исходник и два представления, вернуть путь нужной локали.
    def add(self, code, language, locale, name="", fragment=True, origin=""):
        filename = draft_name(language, code, name)
        payload = filename + "\n" + code
        if not code.strip() or len(payload.encode("utf-8")) >= LIMIT or "\x00" in code:
            return ""
        key = "edit" + hashlib.sha256(payload.encode()).hexdigest()[:28]
        if key not in self.entries:
            self.entries[key] = (filename, language)
            self.write(f"examples/edit/{key}.txt", payload, "example-source")
            for lang in ("en", "ru"):
                path = f"examples/edit/{lang}/{key}.md"
                other = "ru" if lang == "en" else "en"
                notice = ("Code fragment: may require declarations, imports or surrounding program." if fragment
                          else "Source file: open any required modules or project assets separately.")
                if lang == "ru":
                    notice = ("Фрагмент кода: могут потребоваться объявления, импорты или окружающая программа."
                              if fragment else "Исходный файл: нужные модули и ресурсы проекта откройте отдельно.")
                label = "Open in editor" if lang == "en" else "Открыть в редакторе"
                page = (f"# {filename} · {CAPTIONS[language]}\n\n"
                        f"[{other.upper()}](examples/edit/{other}/{key}.md)\n\n"
                        f"{notice}\n\n[{label}](open-example/{key})\n\n"
                        f"```{language}\n{code.rstrip()}\n```\n")
                self.write(path, page, "example-source")
        category = classify(code, language, not fragment)
        if key not in self.review or not fragment:
            self.review[key] = (filename, language, category, origin)
        return f"examples/edit/{locale}/{key}.md"

    # EN/RU: Read only a real local source under the repository root; preserve exact bytes as UTF-8.
    # Читать только настоящий локальный исходник проекта, сохраняя исходный текст UTF-8.
    def linked(self, relative, locale):
        path = (self.root / relative).resolve()
        if self.root not in path.parents or path.suffix.lower() not in {*SUFFIXES, ".as"}:
            return []
        try:
            if path.stat().st_size >= LIMIT:
                return []
            code = path.read_bytes().decode("utf-8")
        except (OSError, UnicodeError):
            return []
        self.dependencies.add(path)
        result = []
        for language in source_languages(path.relative_to(self.root), code):
            project = discover(path, language, code, self.root)
            if project:
                base, entry, files = project
                self.dependencies.update(base / name for name in files)
                if Path(entry).suffix.lower() == ".as" and language != "as2":
                    normalized = str(Path(entry).with_suffix(EXTENSIONS[language]))
                    if normalized not in files:
                        files[normalized] = files.pop(entry)
                        entry = normalized
                key = package_project(self.write, self.projects, entry, files)
                self.review[key] = (entry, language, classify(files[entry].decode("utf-8"), language, True),
                                    path.relative_to(self.root).as_posix())
                result.append((CAPTIONS[language], f"examples/edit/{locale}/{key}.md"))
                continue
            target = self.add(code, language, locale, path.name, fragment=False, origin=path.relative_to(self.root).as_posix())
            if target:
                result.append((CAPTIONS[language], target))
        return result

    # EN/RU: Convert linked sources and fenced examples to local preview links, preserving the original text.
    # Преобразовать связанные исходники и блоки примеров в местные ссылки, сохранив текст.
    def article(self, body, locale, profile="", origin=""):
        lines = []
        fence = None
        captured = []
        languages = ()
        syntax = False
        for line in body.splitlines(keepends=True):
            marker = FENCE.match(line.rstrip("\r\n"))
            if fence is not None:
                lines.append(line)
                if marker and marker[1] == fence and not marker[2]:
                    targets = []
                    code = "".join(captured)
                    for language in languages:
                        target = self.add(code, language, locale, origin=origin)
                        if target:
                            targets.append((CAPTIONS[language], target))
                    if targets:
                        label = "Edit code" if locale == "en" else "Редактировать код"
                        lines.append("\n" + " · ".join(f"[{label} ({lang})]({path})" for lang, path in targets) + "\n\n")
                    fence = None
                else:
                    captured.append(line)
                continue
            if marker:
                fence = marker[1]
                captured = []
                languages = () if syntax else fence_languages(marker[2], profile)
            elif line.lstrip().startswith("#"):
                syntax = bool(SYNTAX_HEAD.match(line)) and not EXAMPLE_HEAD.match(line)
            if fence is None:
                # EN/RU: Resolve repository and course links but never arbitrary remote URLs.
                # Разрешать ссылки проекта и курса, но не произвольные удалённые URL.
                def replace(match):
                    address = unquote(match[2].split("#", 1)[0])
                    if address.startswith(REPO):
                        relative = address[len(REPO):]
                    elif address.startswith(("http:", "https:", "examples/edit/", "open-example/")):
                        return match[0]
                    elif "course/" in address:
                        relative = address.split("course/", 1)[1]
                    elif origin:
                        relative = str(Path(origin).parent / address)
                    else:
                        return match[0]
                    targets = self.linked(relative, locale)
                    if targets:
                        extra = "".join(f" · [{lang}]({path})" for lang, path in targets[1:])
                        return match[1] + targets[0][1] + match[3] + extra
                    return match[0]
                line = LINK.sub(replace, line)
            lines.append(line)
        return "".join(lines)
