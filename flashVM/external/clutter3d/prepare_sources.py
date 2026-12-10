#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Export licensed source profiles and record the applied patches.
# RU: Экспорт профилей исходников с лицензиями и учёт применённых патчей.

"""Export a library source profile from the explicitly selected Git repository."""
import argparse
import hashlib
import json
import pathlib
import shutil
import subprocess
import tarfile
import tempfile

REVISION = "2a616b264f0045a3ba00ce77aa1930ca905956ea"
REPOSITORY = "https://github.com/bhgv/Inferno-OS_Android-Clutter3d.git"
PATHS = ("COPYING", "LICENSE", "sources/clutter-android", "sources/cogl-android",
         "sources/glib-android", "fake-android-application")


LINUX_PATHS = PATHS[:4]


# EN: Copy regular Git archive members into a new subtree. Preserve executable
# bits from Git. Reject links and special files before they can become paths.
# RU: Скопировать обычные элементы архива Git в новый каталог. Сохранить биты
# исполнения из Git. Отклонить ссылки и специальные файлы до их создания.
def export_tree(git, name, destination):
    destination.mkdir(parents=True)
    with tempfile.TemporaryFile() as archive:
        subprocess.check_call(git + ["archive", f"{REVISION}:{name}"], stdout=archive)
        archive.seek(0)
        with tarfile.open(fileobj=archive) as tree:
            for entry in tree:
                relative = pathlib.Path(entry.name)
                if relative.anchor or not relative.parts or ".." in relative.parts:
                    raise RuntimeError(f"invalid Git archive path: {entry.name!r}")
                target = destination / relative
                if entry.isdir():
                    target.mkdir(parents=True, exist_ok=True)
                elif entry.isfile():
                    target.parent.mkdir(parents=True, exist_ok=True)
                    with tree.extractfile(entry) as source, target.open("xb") as output:
                        shutil.copyfileobj(source, output)
                    target.chmod(0o644 | (entry.mode & 0o111))
                else:
                    raise RuntimeError(f"unsupported Git archive entry: {entry.name!r}")


# EN: Export the pinned Git object into an empty output; raise on extraction/patch failure.
# RU: Экспортировать закреплённый объект Git в пустой каталог; ошибка извлечения
# или патча прерывает подготовку.
def prepare(repository, output, linux=False):
    """Use only the Linux libraries when linux is true, otherwise retain Android glue."""
    repository = pathlib.Path(repository).resolve()
    output = pathlib.Path(output).resolve()
    subprocess.check_call(["git", "-C", str(repository), "cat-file", "-e", REVISION + "^{commit}"])
    if output.exists() and any(output.iterdir()):
        raise RuntimeError("output must be absent or empty: " + str(output))
    output.mkdir(parents=True, exist_ok=True)
    paths = LINUX_PATHS if linux else PATHS
    git = ["git", "-C", str(repository)]
    for name in paths[:2]:
        (output / name).write_bytes(subprocess.check_output(git + ["show", f"{REVISION}:{name}"]))
    # Export each subtree directly. Archiving the entire commit with a pathspec
    # can fetch unrelated blobs when Git prepares attributes for a partial clone.
    for name in paths[2:]:
        export_tree(git, name, output / name)
    patch = pathlib.Path(__file__).resolve().parent / "patches" / "linux-android-config.patch"
    actor_patch = patch.parent / "actor-subpixel.patch"
    linux_patch = patch.parent / "linux-flashvm-profile.patch"
    patches = (patch, actor_patch, linux_patch) if linux else (patch, actor_patch)
    for selected in patches:
        subprocess.check_call(["patch", "--batch", "-p1", "-i", str(selected)], cwd=output)
    manifest = {"repository": REPOSITORY, "revision": REVISION, "included": list(paths),
                "excluded": ["inferno-os"],
                "patch_sha256": hashlib.sha256(patch.read_bytes()).hexdigest(),
                "actor_patch_sha256": hashlib.sha256(actor_patch.read_bytes()).hexdigest()}
    if linux:
        manifest["profile"] = "flashvm-linux"
        manifest["linux_profile_patch_sha256"] = hashlib.sha256(linux_patch.read_bytes()).hexdigest()
    (output / "clutter3d-source.json").write_text(json.dumps(manifest, indent=2) + "\n")
    if (output / "inferno-os").exists():
        raise RuntimeError("unexpected excluded client in export")
    return output


# EN: Parse a local repository, output path and source profile from the command line.
# RU: Прочитать пути локального репозитория и вывода и профиль исходников из командной строки.
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--repository", required=True, help="local Git repository containing pinned revision")
    parser.add_argument("--output", required=True, help="new or empty SDK source directory")
    parser.add_argument("--linux", action="store_true", help="export the compact FlashVM Linux profile")
    args = parser.parse_args()
    print(prepare(args.repository, args.output, args.linux))


if __name__ == "__main__":
    main()
