# Copyright (c) 2026 bhgv
# EN: Package the AS3 course's repository-relative links as installed help resources.
# RU: Упаковать относительные ссылки курса AS3 как ресурсы установленной справки.

from pathlib import Path
import posixpath
import re
import sys

from build_tutorials import TUTORIALS

ROOT = TUTORIALS.parents[1]  # EN/RU: Repository root / корень репозитория.
COURSE = ROOT / "ide/as3/course"  # EN/RU: Authored lessons' source examples / исходники примеров курса.
EDITABLE = ("Hello", "Steps")  # EN/RU: Standalone AS3 document classes / самостоятельные классы документа AS3.
LINK = re.compile(r"(\]\()([^\s()]+)(\))")  # EN/RU: Inline destinations outside code fences / адреса вне блоков кода.


# EN: Use archive-relative names for tutorials and exact repository identities for course dependencies.
# RU: Адресовать уроки относительно архива, а зависимости курса по точным путям репозитория.
def archive_path(path):
    if TUTORIALS in path.parents:
        return "tutorials/" + path.relative_to(TUTORIALS).as_posix()
    return "course/" + path.relative_to(ROOT).as_posix()


# EN: Rewrite a course page's local destinations, collecting the exact installed file identities.
# RU: Переписать местные адреса страницы курса, сохранив точные имена файлов для пакета.
def project_page(path, dependencies):
    source = path.read_text(encoding="utf-8")
    directory = posixpath.dirname(archive_path(path))

    def destination(match):
        relative, separator, fragment = match[2].partition("#")
        if not relative or relative.startswith(("/", "https:", "http:", "mailto:")):
            return match[0]
        target = (path.parent / relative).resolve()
        if ROOT not in target.parents or not target.is_file():
            raise ValueError(f"{path}: missing course link {match[2]}")
        if TUTORIALS not in target.parents:
            dependencies.add(target)
        link = posixpath.relpath(archive_path(target), directory)
        return match[1] + link + separator + fragment + match[3]

    fenced = False
    lines = []
    for line in source.splitlines(keepends=True):
        if line.startswith("```"):
            fenced = not fenced
        lines.append(line if fenced else LINK.sub(destination, line))
    return "".join(lines)


# EN: Prepare both language editions and the files directly linked from their lessons and course index.
# RU: Подготовить обе языковые версии и файлы, на которые ведут ссылки уроков и оглавления.
def course_pages():
    indexes = sorted(COURSE.glob("README*.md"))
    lessons = sorted(TUTORIALS.glob("as3-course-*.md"))
    dependencies = set(indexes)
    pages = {path: project_page(path, dependencies) for path in indexes + lessons}
    return pages, dependencies


# EN: Write course resources into the lesson volume; reuse the help editor's read-only source route.
# RU: Записать ресурсы курса в том уроков и использовать штатный путь чтения примеров для редактора.
def write_course(write, editable=None):
    pages, dependencies = course_pages()
    for path in sorted(dependencies):
        text = pages[path] if path in pages else path.read_text(encoding="utf-8")
        if editable is not None and path in pages:
            locale = "ru" if path.name.endswith(".ru.md") else "en"
            text = editable.article(text, locale, "as3", path.relative_to(ROOT).as_posix())
            pages[path] = text
        write(archive_path(path), text, "lesson-actionscript-3-course")
    examples = []
    for name in EDITABLE:
        source = COURSE / f"{name}.as3"
        write(f"examples/as3/{name}.as3", source.read_text(encoding="utf-8"), "as3")
        examples.append((archive_path(source), "", name))
    lessons = {archive_path(path): page for path, page in pages.items() if path not in dependencies}
    return lessons, examples


if __name__ == "__main__":
    if sys.argv[1:] != ["--dependencies"]:
        raise SystemExit("usage: build_course_help.py --dependencies")
    pages, dependencies = course_pages()
    print("\n".join(str(path) for path in sorted(pages.keys() | dependencies)))
