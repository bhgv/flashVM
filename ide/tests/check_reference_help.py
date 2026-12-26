# Copyright (c) 2026 bhgv
"""Verify the paired reference, including its SQLite history. / Проверить справку и историю SQLite."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
import sqlite3
import tarfile
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile
from zlib import compress

from check_paired_desktop import build_movie, paired_exchange
from check_scene_authoring import decode_cws

# EN: Run one production desktop reading and updating the same history file.
# RU: Запустить штатную IDE для чтения и обновления одной базы истории.
def verify(args, package, directory, history, mode, previous, marker):
    directory.mkdir()
    (directory / "sample.as2").write_text("trace(42);\n", encoding="ascii")

    # EN: Scope SQLite and the locale to the fixture's player process.
    # RU: Задать SQLite и локаль только для тестового процесса плеера.
    def player(connection):
        return ("env", "FVM_IDE_LANGUAGE=ru", "FVM_IDE_HISTORY=1", f"FVM_IDE_HISTORY_FILE={history}",
                args.player, *connection, mode, "--window")

    # EN: Run the ordinary desktop module against the inherited paired session.
    # RU: Запустить штатный модуль IDE на переданной парной сессии.
    def desktop(connection):
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--document", "/sample.as2",
                "--", "--native-spawn", mode, package / "desktop-paired.dis")

    paired_exchange(directory, player, desktop, "PASS MovieClip desktop", (
        "PASS reference article, copy, search, history and canonical names", f"REFERENCE history={previous}",
        f"REFERENCE external={marker}", "PASS AS2 full-text PDF search and article navigation",
    ), timeout=100)
    with sqlite3.connect(history) as db:
        queries = db.execute("SELECT key, query FROM help_search ORDER BY rank DESC").fetchall()
    if queries != [("geturl", "getUrl")]:
        raise RuntimeError(f"{mode}: unexpected search history {queries!r}")
    print(f"PASS {mode}: reference search and SQLite history", flush=True)


# EN: Repack the text topic as an alternative read-only filesystem volume.
# RU: Перепаковать тему текста альтернативным файловым томом для чтения.
def write_sqlar(path, members):
    with sqlite3.connect(path) as database:
        database.execute("CREATE TABLE sqlar(name TEXT PRIMARY KEY,mode INT,mtime INT,sz INT,data BLOB)")
        for name, content in members.items():
            packed = compress(content)
            database.execute("INSERT INTO sqlar VALUES(?,?,?,?,?)",
                             (name, 0o100444, 0, len(content), packed if len(packed) < len(content) else content))


# EN: Check that the generated catalogue and both articles match the actual VFS surface.
# RU: Проверить соответствие каталога и статей на двух языках фактическому API VFS.
def verify_vfs_reference(package):
    help_dir = package / "help"
    retired = {"vfs.callInt", "vfs.launch", "vfs.close", "vfs.newChannel", "vfs.publishChannel",
               "channel.ref", "vfs.newTable", "chan", "vfs.localChannel", "vfs.resultChannel", "channel.create", "vfs.intVariable", "vfs.liveVariable", "vfs.acceptIntRef", "vfs.intRefBytes"}
    with ZipFile(help_dir / "catalog.zip") as catalogue:
        for language in ("as1", "as2"):
            rows = catalogue.read(f"catalog/{language}.tsv").decode("utf-8").splitlines()
            entries = {row.split("\t")[0] for row in rows}
            if (retired & entries or any(entry.partition(".")[0] in {"styxRpc", "styxrpc"} for entry in entries)
                    or not {"vfs.call", "vfs.chan", "vfs.loadModule", "vfs.moduleInfo",
                            "vfs.openMessages", "vfs.packSparse", "vfs.publishMessages", "vfs.publishObject",
                            "vfs.srecord", "vfs.srecordData", "vfs.unload", "vfs.unpackSparse"} <= entries):
                raise RuntimeError(f"{language}: stale VFS declarations in the help catalogue")
    with ZipFile(help_dir / "files-network.zip") as articles:
        for language in ("en", "ru"):
            article = articles.read(f"reference/avm1/{language}/vfs.call.md")
            if b"args:Array" not in article or b'"realMagnitude"' not in article:
                raise RuntimeError(f"{language}: vfs.call reference is missing its parameters or example")


# EN: Require each packaged AS1/AS2 declaration to resolve to a page and search row in both locales.
# RU: Проверить страницу и строку поиска для каждого объявления AS1/AS2 в обеих локалях.
def verify_avm1_reference(package):
    help_dir = package / "help"
    with ZipFile(help_dir / "catalog.zip") as catalogue:
        declarations = set()
        for language in ("as1", "as2"):
            for row in catalogue.read(f"catalog/{language}.tsv").decode("utf-8").splitlines():
                name, kind, *_ = row.split("\t")
                if kind != "keyword":
                    declarations.add(name)
        paths = set()
        for volume in help_dir.glob("*.zip"):
            with ZipFile(volume) as articles:
                paths.update(articles.namelist())
        for language in ("en", "ru"):
            indexed = {
                row.split("\t", 1)[0]
                for row in catalogue.read(f"index/avm1/{language}.tsv").decode("utf-8").splitlines()
            }
            missing = sorted(name for name in declarations
                             if name not in indexed or f"reference/avm1/{language}/{name}.md" not in paths)
            if missing:
                raise RuntimeError(f"{language}: undocumented AVM1 declarations {', '.join(missing)}")
    print(f"PASS bilingual AVM1 articles and search: {len(declarations)} declarations", flush=True)


# EN: Require AS3 member coverage, reciprocal links and the original SVG plus its projection.
# RU: Проверить состав API AS3, взаимные ссылки и SVG вместе с его проекцией.
def verify_as3_reference(package):
    with ZipFile(package / "help/catalog.zip") as catalogue, ZipFile(package / "help/as3.zip") as volume:
        rows = {row[0]: row for row in (line.split("\t") for line in
                catalogue.read("catalog/as3.tsv").decode().splitlines()) if row[1] != "keyword"}
        expected = {"Array.CASEINSENSITIVE": "constant", "Math.PI": "constant",
                    "flash.events.MouseEvent.CLICK": "constant", "flash.ui.Keyboard.ESCAPE": "constant",
                    "flash.utils.getTimer": "function", "flash.text.TextField.setTextFormat": "method"}
        if any(rows.get(name, [None, None])[1] != kind for name, kind in expected.items()):
            raise RuntimeError("AS3 catalogue lacks a native function, method or constant")
        for name in rows:
            for language in ("en", "ru"):
                page = volume.read(f"reference/as3/{language}/{name}.md").decode()
                other = "ru" if language == "en" else "en"
                if f"../{other}/{name}.md" not in page:
                    raise RuntimeError(f"AS3 article has no reciprocal language link: {language}/{name}")
                _, kind, signature, *_ = rows[name]
                if kind in {"constant", "function", "method"}:
                    section = ("Значение" if kind == "constant" else "Параметры") if language == "ru" else (
                        "Value" if kind == "constant" else "Parameters")
                    example = "Пример" if language == "ru" else "Example"
                    example_body = page.partition(f"## {example}\n")[2].split("\n## ", 1)[0]
                    if not signature or signature not in page or f"## {section}\n" not in page or (
                            "```actionscript" not in example_body):
                        raise RuntimeError(f"AS3 API article lacks its declaration, contract or example: {language}/{name}")
        details = {
            "Array.CASEINSENSITIVE": ("const CASEINSENSITIVE:uint = 1", "items.sort(Array.CASEINSENSITIVE)"),
            "flash.utils.setTimeout": ("closure:Function, delay:Number, ...arguments", "задержка", "250"),
            "flash.display.Graphics.beginFill": ("color:uint, alpha:Number = 1", "0xRRGGBB", "drawRect"),
        }
        for name, fragments in details.items():
            page = volume.read(f"reference/as3/ru/{name}.md").decode()
            if any(fragment.casefold() not in page.casefold() for fragment in fragments):
                raise RuntimeError(f"AS3 Russian article lacks a verified contract or practical example: {name}")
        verified = sum(row[1] in {"constant", "function", "method"} for row in rows.values())
        print(f"PASS bilingual AS3 signatures, API contracts and examples: {verified} declarations", flush=True)
        article = volume.read("reference/as3/ru/flash.text.TextField.md").decode()
        if "(flash.text.TextField.setTextFormat.md)" not in article or not {
                "images/text-format.svg", "images/text-format.svg.draw"} <= set(volume.namelist()):
            raise RuntimeError("AS3 text help must include its local API link and both diagram resources")


# EN: Reopen the same database in another player process and VM execution mode.
# RU: Повторно открыть ту же базу в другом процессе плеера и режиме VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    parser.add_argument("--assets", type=Path, help="Installed DesktopIDE bytecode and resources")
    args = parser.parse_args()
    assets = args.assets.resolve() if args.assets else args.disvm
    with TemporaryDirectory(prefix="paired-reference-") as temporary:
        work = Path(temporary)
        package = work / "package"
        package.mkdir()
        for module in assets.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(assets / "fonts", package / "fonts")
        copytree(assets / "help", package / "help")
        verify_avm1_reference(package)
        verify_vfs_reference(package)
        verify_as3_reference(package)
        probe = Path(__file__).with_name("paired-reference-help.as")
        probes = (probe.with_name("paired-reference-files.as"),
                  probe.with_name("paired-reference-volumes.as"),
                  probe.with_name("paired-reference-full-text.as"), probe)
        movie = build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, probes)
        article = "reference/avm1/ru/TextFormat.md"
        text_zip = package / "help/text.zip"
        with ZipFile(text_zip) as volume:
            members = {member: volume.read(member) for member in volume.namelist()}
        if not {"images/text-format.svg", "images/text-format.svg.draw", article} <= members.keys():
            raise RuntimeError("text reference and illustrations must share one volume")
        original = members[article].rstrip()
        zip_marker = "Из тома ZIP 413"
        sqlite_marker = "Из тома SQLite 413"
        installed = assets / "desktop-view.swf"
        prose = ("F1 Help; PageUp/Down pages.", "The new window contains a blank Stage",
                 "Run a loaded named task in a FlashVM worker")
        for artifact in (movie, installed, args.player, args.disvm / "disvm",
                         package / "desktop-ide.dis", package / "idebuiltins.dis"):
            data = artifact.read_bytes()
            if artifact.suffix == ".swf":
                data = decode_cws(data)
            if any(value.encode("utf-8") in data for value in (zip_marker, sqlite_marker, *prose)):
                raise RuntimeError(f"help content found in {artifact.name}")
        history = work / "history.sqlite3"
        members[article] = original + b"\n\n" + zip_marker.encode()
        with ZipFile(text_zip, "w", ZIP_DEFLATED) as volume:
            for name, content in members.items():
                volume.writestr(name, content)
        verify(args, package, work / "interpreter", history, "--no-jit", "", zip_marker)

        members[article] = original + b"\n\n" + sqlite_marker.encode()
        write_sqlar(text_zip.with_suffix(".sqlar"), members)
        mounts = package / "help/mounts.tsv"
        mounts.write_text(mounts.read_text().replace("help/text.zip", "help/text.sqlar"), encoding="utf-8")
        text_zip.unlink()
        archive_package = work / "archive-package"
        archive_package.mkdir()
        copy2(package / "desktop-paired.dis", archive_package / "desktop-paired.dis")
        with tarfile.open(archive_package / "ide-assets.tar", "w") as volume:
            for path in sorted(package.rglob("*")):
                if path.is_file():
                    volume.add(path, path.relative_to(package).as_posix())
        verify(args, archive_package, work / "jit", history, "--jit", "getUrl", sqlite_marker)


if __name__ == "__main__":
    main()
