# Copyright (c) 2026 bhgv
# EN: Build independent archive, Git and SQLite fixtures and run native guest Sys calls.
# RU: Подготовить независимые архивы, Git и SQLite, проверить нативные вызовы Sys.
import ctypes as c
from ctypes.util import find_library
from io import BytesIO
from pathlib import Path
import shutil
import sqlite3
import subprocess
import sys
import tarfile
import tempfile
import zipfile
import zlib

from test_owner_location import compile_image


# EN: Generate a real ISO9660 filesystem with Rock Ridge filenames; own the writer.
# RU: Создать настоящую ISO9660 с именами Rock Ridge; закрыть используемый writer.
def make_iso(path, files, archive_library):
    library = c.CDLL(archive_library)
    signatures = {
        "archive_write_new": (c.c_void_p, ()),
        "archive_write_set_format_iso9660": (c.c_int, (c.c_void_p,)),
        "archive_write_open_filename": (c.c_int, (c.c_void_p, c.c_char_p)),
        "archive_write_header": (c.c_int, (c.c_void_p, c.c_void_p)),
        "archive_write_data": (c.c_ssize_t, (c.c_void_p, c.c_void_p, c.c_size_t)),
        "archive_write_free": (c.c_int, (c.c_void_p,)),
        "archive_entry_new": (c.c_void_p, ()),
        "archive_entry_free": (None, (c.c_void_p,)),
        "archive_entry_set_pathname": (None, (c.c_void_p, c.c_char_p)),
        "archive_entry_set_mode": (None, (c.c_void_p, c.c_uint)),
        "archive_entry_set_size": (None, (c.c_void_p, c.c_int64)),
    }
    for name, (result, arguments) in signatures.items():
        function = getattr(library, name)
        function.restype = result
        function.argtypes = arguments
    writer = library.archive_write_new()
    if not writer:
        raise RuntimeError("cannot allocate ISO writer")
    try:
        if library.archive_write_set_format_iso9660(writer) or library.archive_write_open_filename(writer, bytes(path)):
            raise RuntimeError("cannot open ISO writer")
        for name, content in files.items():
            entry = library.archive_entry_new()
            try:
                library.archive_entry_set_pathname(entry, name.encode())
                library.archive_entry_set_mode(entry, 0o100644)
                library.archive_entry_set_size(entry, len(content))
                if library.archive_write_header(writer, entry) != 0 or (
                    library.archive_write_data(writer, content, len(content)) != len(content)
                ):
                    raise RuntimeError(f"cannot write ISO entry {name}")
            finally:
                library.archive_entry_free(entry)
    finally:
        if library.archive_write_free(writer):
            raise RuntimeError("cannot finalize ISO")


# EN: Create ZIP, TAR and gzip-TAR without materializing their members on disk.
# RU: Создать ZIP, TAR и gzip-TAR без размещения их файлов на диске.
def make_archives(work, files):
    with zipfile.ZipFile(work / "assets.zip", "w", zipfile.ZIP_DEFLATED) as archive:
        for name, content in files.items():
            archive.writestr(name, content)
        link = zipfile.ZipInfo("sub/link")
        link.create_system = 3
        link.external_attr = 0o120777 << 16
        archive.writestr(link, "/etc/passwd")
    for extension, mode in (("tar", "w"), ("tar.gz", "w:gz")):
        with tarfile.open(work / f"assets.{extension}", mode) as archive:
            for name, content in files.items():
                entry = tarfile.TarInfo("./" + name)
                entry.size = len(content)
                entry.mtime = 1730000000
                archive.addfile(entry, BytesIO(content))
            link = tarfile.TarInfo("sub/link")
            link.type = tarfile.SYMTYPE
            link.linkname = "/etc/passwd"
            archive.addfile(link)
    with zipfile.ZipFile(work / "unsafe.zip", "w") as archive:
        archive.writestr("../outside", b"escaping path")


# EN: Pin a committed tree and pack its objects before changing the working copy.
# RU: Закрепить дерево коммита, упаковать его объекты и изменить рабочую копию.
def make_git(work, files):
    repository = work / "repository"
    repository.mkdir()
    for name, content in files.items():
        file = repository / name
        file.parent.mkdir(parents=True, exist_ok=True)
        file.write_bytes(content)
    (repository / "sub/link").symlink_to("/etc/passwd")
    for arguments in (("init", "--quiet"), ("add", "-A"), ("commit", "--quiet", "-m", "volume"), ("gc", "--quiet")):
        subprocess.run(["git", "-c", "user.name=Volume Fixture", "-c", "user.email=fixture@example.invalid",
                        "-c", "commit.gpgsign=false", "-C", str(repository), *arguments], check=True, timeout=15)
    (repository / "sub/guide.txt").write_text("dirty working tree", encoding="utf-8")


# EN: Generate a standard SQLite Archive with compressed, uncompressed and link entries.
# RU: Создать стандартный архив SQLite со сжатыми, обычными файлами и ссылками.
def make_sqlar(path, files):
    with sqlite3.connect(path) as database:
        database.execute("CREATE TABLE sqlar(name TEXT PRIMARY KEY,mode INT,mtime INT,sz INT,data BLOB)")
        for name, content in files.items():
            compressed = zlib.compress(content)
            data = compressed if len(compressed) < len(content) else content
            database.execute("INSERT INTO sqlar VALUES(?,?,?,?,?)", (name, 0o100644, 1730000000, len(content), data))
        database.execute("INSERT INTO sqlar VALUES('sub/link', 40960, 1730000000, -1, '/etc/passwd')")


# EN: Execute a guest with isolated disks and require either success or the specified mount error.
# RU: Запустить гостя с изолированными дисками, проверить успех либо ожидаемый отказ при монтировании.
def run(runtime, work, mode, options, fail=None):
    command = [str(runtime), "--native-spawn", mode, *options, str(work / "main.dis")]
    process = subprocess.run(command, cwd=work, capture_output=True, text=True, timeout=35)
    output = process.stdout + process.stderr
    if fail:
        if not process.returncode or fail not in output or "PASS DisVM volumes" in output:
            raise RuntimeError(output)
    elif process.returncode or "PASS DisVM volumes" not in process.stdout:
        raise RuntimeError(output)


# EN: Run the installed shell, mount nested archive files and verify persisted SQLite content.
# RU: Запустить поставляемую оболочку, подключить вложенные архивы и проверить сохранённые данные SQLite.
def shell_mounts(runtime, compiler, include, root, work):
    shell = work / "shell-test"
    shell.mkdir()
    shutil.copytree(runtime.parent / "shell", shell / "shell")
    for library in (shell / "shell/lib").glob("*.dis"):
        shutil.copy2(library, shell / library.name)
    files = BytesIO()
    with tarfile.open(fileobj=files, mode="w") as nested:
        entry = tarfile.TarInfo("nested.txt")
        entry.size = 6
        nested.addfile(entry, BytesIO(b"nested"))
    make_sqlar(shell / "help.sqlar", {"folder/help.txt": b"sqlite inside archive"})
    with zipfile.ZipFile(shell / "assets.zip", "w", zipfile.ZIP_DEFLATED) as bundle:
        bundle.writestr("sub/guide.txt", b"vector guide")
        bundle.writestr("nested.tar", files.getvalue())
        bundle.write(shell / "help.sqlar", "help.sqlar")
    compile_image(compiler, include, root, root / "fixtures/volumes/shell.b", shell / "shell-test.dis")
    (shell / "alias.sqlite").symlink_to("shell-state.sqlite")
    for mode in ("--no-jit", "--jit"):
        result = subprocess.run([runtime, "--native-spawn", mode, shell / "shell-test.dis"],
                                cwd=shell, capture_output=True, text=True, timeout=30)
        if result.returncode or "PASS shell volume commands" not in result.stdout:
            raise RuntimeError(result.stdout + result.stderr)
        for name, expected in (("archive-output", b"vector guide"), ("nested-output", b"nested"),
                               ("sqlite-output", b"persisted\n"), ("embedded-output", b"sqlite inside archive")):
            if (shell / name).read_bytes() != expected:
                raise RuntimeError(f"invalid shell volume output from {name}")
        print(f"PASS shell mounts {mode}")


# EN: Generate fixtures, run interpreter and JIT, and inspect persisted bytes with another SQLite client.
# RU: Подготовить данные, запустить интерпретатор и JIT, проверить байты другим клиентом SQLite.
def main():
    runtime, compiler, include = (Path(arg).resolve() for arg in sys.argv[1:4])
    archive_library = find_library("archive")
    if not archive_library or not find_library("git2") or not shutil.which("git"):
        return 77
    root = Path(__file__).resolve().parent
    fixture = root / "fixtures/volumes"
    with tempfile.TemporaryDirectory(prefix="disvm-volumes-") as directory:
        work = Path(directory)
        compile_image(compiler, include, root, fixture / "main.b", work / "main.dis", (fixture,))
        compile_image(compiler, include, root, fixture / "witness.b", work / "witness.dis", (fixture,))
        files = {f"sub/item-{i:02}.txt": b"only one entry" for i in range(40)}
        files.update({"sub/guide.txt": b"vector guide", "sub/урок.txt": b"utf8 name",
                      "sub/large.bin": b"0123" * 49152, "witness.dis": (work / "witness.dis").read_bytes()})
        make_archives(work, files)
        make_iso(work / "assets.iso", files, archive_library)
        make_git(work, files)
        make_sqlar(work / "assets.sqlar", files)
        mounts = ["--mount-archive", "assets.zip", "/vol-zip", "--mount-archive", "assets.tar", "/vol-tar",
                  "--mount-archive", "assets.tar.gz", "/vol-tgz", "--mount-archive", "assets.iso", "/vol-iso",
                  "--mount-git", "repository", "HEAD", "/vol-git",
                  "--mount-sqlite-ro", "assets.sqlar", "/vol-sqlar"]
        for mode in ("--no-jit", "--jit"):
            database = work / f"{mode[2:]}.sqlite"
            run(runtime, work, mode, [*mounts, "--mount-sqlite", str(database), "/vol-db"])
            run(runtime, work, mode, [*mounts, "--mount-sqlite-ro", str(database), "/vol-db"])
            with sqlite3.connect(database) as connection:
                entries = connection.execute("SELECT name,data FROM dvm_files ORDER BY id").fetchall()
                if entries != [(".", None), ("frames", None), ("state", b"ABC\0\0Z")]:
                    raise RuntimeError(f"unexpected persisted database entries: {entries}")
            print(f"PASS volumes {mode}")
        with sqlite3.connect(work / "other.sqlite") as connection:
            connection.executescript("CREATE TABLE unrelated (value TEXT); INSERT INTO unrelated VALUES('original');")
        before = (work / "other.sqlite").read_bytes()
        run(runtime, work, "--no-jit", ["--mount-sqlite", "other.sqlite", "/vol-db"], "expected an empty SQLite database")
        if (work / "other.sqlite").read_bytes() != before:
            raise RuntimeError("a refused SQLite mount changed the original file")
        run(runtime, work, "--no-jit", ["--mount-archive", "unsafe.zip", "/vol-zip"], "invalid archive")
        run(runtime, work, "--no-jit", ["--mount-git", "repository", "absent", "/vol-git"], "does not resolve to a tree")
        shell_mounts(runtime, compiler, include, root, work)
    return 0


if __name__ == "__main__":
    sys.exit(main())
