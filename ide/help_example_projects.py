# Copyright (c) 2026 bhgv
"""Resolve local source dependencies and package complete help projects.
Разрешить местные зависимости и упаковать целые проекты справки."""
import hashlib
import json
from pathlib import Path
import re

IMPORT = re.compile(r"(?m)^\s*import\s+([A-Za-z_][\w.]*(?:\.\*)?)\s*;")
INCLUDE = re.compile(r'(?m)^\s*(?:#include|include)\s+"([^"]+)"')
PACKAGE = re.compile(r"(?m)^\s*package\s+([\w.]+)\s*\{")
SAFE = re.compile(r"[A-Za-z0-9_-][A-Za-z0-9_.-]*", re.ASCII)
FILE_LIMIT = 4 * 1024 * 1024
PROJECT_LIMIT = 32 * 1024 * 1024


# EN: Check relative member names before packaging; never follow paths outside the project.
# RU: Проверить имена файлов; не выходить из каталога проекта.
def member(base, path):
    try:
        relative = path.resolve().relative_to(base)
    except ValueError:
        return None
    if not relative.parts or any(not SAFE.fullmatch(part) for part in relative.parts):
        return None
    return relative.as_posix()


# EN: Resolve an explicitly authored manifest, or infer a package root from an AS3 declaration.
# RU: Прочитать явный манифест или определить корень пакета AS3.
def project_root(path, language, code, repo):
    for base in (path.parent, *path.parents[1:]):
        if base == repo.parent:
            break
        manifest = base / "help-project.json"
        if manifest.is_file():
            spec = json.loads(manifest.read_text(encoding="utf-8"))
            if member(base, path) in [spec["entry"], *spec["files"]]:
                return base, spec
        if base == repo:
            break
    base = path.parent
    if language == "as3":
        match = PACKAGE.search(code)
        if match:
            for part in reversed(match[1].split(".")):
                if base.name != part:
                    return path.parent, None
                base = base.parent
    return base, None


# EN: Gather transitively imported project-local AS3 or included Limbo/AVM1 sources.
# RU: Собрать транзитивные локальные импорты AS3 и включения Limbo/AVM1.
def discover(path, language, code, repo):
    base, spec = project_root(path, language, code, repo)
    entry = (base / spec["entry"]).resolve() if spec else path
    pending = [entry]
    if spec:
        pending.extend((base / name).resolve() for name in spec["files"])
    result = {}
    while pending:
        source = pending.pop()
        name = member(base, source)
        if not name or name in result or not source.is_file():
            continue
        data = source.read_bytes()
        if len(data) > FILE_LIMIT:
            raise ValueError(f"Help project member exceeds file service limit: {source}")
        result[name] = data
        if source.suffix.lower() not in {".as", ".as1", ".as2", ".as3", ".b", ".m", ".bs"}:
            continue
        text = data.decode("utf-8")
        for include in INCLUDE.findall(text):
            candidate = (source.parent / include).resolve()
            if member(base, candidate) and candidate.is_file():
                pending.append(candidate)
        if language == "as3":
            for imported in IMPORT.findall(text):
                if imported.startswith(("flash.", "avmplus.")):
                    continue
                target = base.joinpath(*imported.split("."))
                if imported.endswith(".*"):
                    pending.extend(target.parent.glob("*.as3"))
                    pending.extend(target.parent.glob("*.as"))
                else:
                    pending.extend(item for item in (target.with_suffix(".as3"), target.with_suffix(".as"))
                                   if item.is_file())
    if spec and any(name not in result for name in [spec["entry"], *spec["files"]]):
        raise ValueError(f"Incomplete help project manifest at {base}")
    if len(result) <= 1:
        return None
    if len(result) > 1024 or sum(map(len, result.values())) > PROJECT_LIMIT:
        raise ValueError(f"Help project exceeds workspace import budget: {base}")
    return base, member(base, entry), result


# EN: Write exact project bytes with a separate manifest; return stable preview identity.
# RU: Записать точные байты проекта и манифест; вернуть стабильный ключ.
def package_project(write, projects, entry, files):
    digest = hashlib.sha256(entry.encode())
    for name, data in sorted(files.items()):
        digest.update(name.encode() + b"\0" + hashlib.sha256(data).digest())
    key = "edit" + digest.hexdigest()[:28]
    if key not in projects:
        members = [entry, *sorted(name for name in files if name != entry)]
        prefix = f"examples/edit/project/{key}"
        write(f"{prefix}.tsv", "\n".join(members) + "\n", "example-source")
        for name in members:
            write(f"{prefix}/{name}", files[name], "example-source")
        for locale, caption in (("en", "Open complete project"), ("ru", "Открыть проект целиком")):
            other = "ru" if locale == "en" else "en"
            title = "Project files" if locale == "en" else "Файлы проекта"
            source = files[entry].decode("utf-8")
            page = (f"# {entry}\n\n[{other.upper()}](examples/edit/{other}/{key}.md)\n\n"
                    f"[{caption}](open-example/{key})\n\n## {title}\n\n"
                    + "\n".join(f"- `{name}`" for name in members) + "\n\n"
                    + "```\n" + source.rstrip() + "\n```\n")
            write(f"examples/edit/{locale}/{key}.md", page, "example-source")
        projects[key] = (entry, len(members))
    return key
