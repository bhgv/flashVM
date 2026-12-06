# Copyright (c) 2026 bhgv
"""Verify the paired reference, including its SQLite history. / Проверить справку и историю SQLite."""

import argparse
from pathlib import Path
from shutil import copy2, copytree
import sqlite3
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile

from check_paired_desktop import build_movie, paired_exchange

ROOT = Path(__file__).resolve().parents[2]  # Installed asset provenance / исходники ресурсов.


# EN: Run one production desktop reading and updating the same history file.
# RU: Запустить штатную IDE для чтения и обновления одной базы истории.
def verify(args, package, assets, directory, history, mode, previous, marker):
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
        return (args.disvm / "disvm", *connection, "--at", "/rpc", "--assets", assets, "--document", "/sample.as2",
                "--", "--native-spawn", mode, package / "desktop-paired.dis")

    paired_exchange(directory, player, desktop, "PASS MovieClip desktop", (
        "PASS reference article, copy, search, history and compatibility names", f"REFERENCE history={previous}",
        f"REFERENCE external={marker}",
    ), timeout=25)
    with sqlite3.connect(history) as db:
        queries = db.execute("SELECT key, query FROM help_search ORDER BY rank DESC").fetchall()
    if queries != [("geturl", "getUrl")]:
        raise RuntimeError(f"{mode}: unexpected search history {queries!r}")
    print(f"PASS {mode}: reference search and SQLite history", flush=True)


# EN: Reopen the same database in another player process and VM execution mode.
# RU: Повторно открыть ту же базу в другом процессе плеера и режиме VM.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("disvm", "player", "as2", "fir", "swl"):
        parser.add_argument("--" + name, required=True, type=lambda path: Path(path).resolve())
    args = parser.parse_args()
    with TemporaryDirectory(prefix="paired-reference-") as temporary:
        work = Path(temporary)
        package = work / "package"
        package.mkdir()
        for module in args.disvm.glob("*.dis"):
            copy2(module, package / module.name)
        copytree(ROOT / "ide/assets/fonts", package / "fonts")
        copytree(args.disvm / "help", package / "help")
        probe = Path(__file__).with_name("paired-reference-help.as")
        probes = (probe.with_name("paired-reference-files.as"), probe)
        movie = build_movie(package / "desktop-view.swf", args.as2, args.fir, args.swl, probes)
        article = package / "help/reference/avm1/ru/TextFormat.md"
        original = article.read_text(encoding="utf-8").rstrip()
        disk_marker = "Из каталога VFS 402"
        zip_marker = "Из ZIP тома VFS 402"
        installed = args.disvm / "desktop-view.swf"
        prose = ("F1 Help; PageUp/Down pages.", "The new window contains a blank Stage",
                 "Run a loaded named task in a FlashVM worker")
        for artifact in (movie, installed, args.player, args.disvm / "disvm",
                         package / "desktop-ide.dis", package / "idebuiltins.dis"):
            data = artifact.read_bytes()
            if any(value.encode("utf-8") in data for value in (disk_marker, zip_marker, *prose)):
                raise RuntimeError(f"help content found in {artifact.name}")
        history = work / "history.sqlite3"
        article.write_text(original + "\n\n" + disk_marker, encoding="utf-8")
        verify(args, package, package, work / "interpreter", history, "--no-jit", "", disk_marker)
        article.write_text(original + "\n\n" + zip_marker, encoding="utf-8")
        archive = work / "ide-assets.zip"
        with ZipFile(archive, "w", ZIP_DEFLATED) as volume:
            for path in sorted(package.rglob("*")):
                if path.is_file():
                    volume.write(path, path.relative_to(package).as_posix())
        verify(args, package, archive, work / "jit", history, "--jit", "getUrl", zip_marker)


if __name__ == "__main__":
    main()
