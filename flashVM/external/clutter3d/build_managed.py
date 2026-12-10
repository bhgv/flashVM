#!/usr/bin/env python3
# Copyright (c) 2026 bhgv
# EN: Cache and build the pinned optional Linux SDK for the workspace builder.
# RU: Кэширование и сборка закреплённого необязательного SDK Linux для проекта.

import argparse
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

from prepare_sources import REPOSITORY, REVISION, prepare


HERE = Path(__file__).resolve().parent
JSON_GLIB = HERE.parent / "json-glib"  # EN/RU: Private SDK recipe / Рецепт частного SDK.


# EN: Find or fetch the pinned Git object in the locked cache. An explicit local
# repository is read only. The caller owns the cache and handles subprocess errors.
# RU: Найти или получить закреплённый объект Git под блокировкой кэша. Указанный
# локальный репозиторий доступен только на чтение. Вызвавшая сторона обрабатывает ошибки.
def source_repository(cache):
    local = os.environ.get("FVM_CLUTTER3D_SOURCE_REPOSITORY")
    if local:
        return Path(local).expanduser().resolve()
    repository = cache / "upstream.git"
    if not repository.exists():
        subprocess.check_call(["git", "init", "--quiet", "--bare", str(repository)])
    git = ["git", "-C", str(repository)]
    found = subprocess.run(git + ["cat-file", "-e", REVISION + "^{commit}"],
                           stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    if found.returncode != 0:
        subprocess.check_call(git + ["config", "remote.origin.url", REPOSITORY])
        subprocess.check_call(git + ["config", "remote.origin.promisor", "true"])
        subprocess.check_call(git + ["config", "remote.origin.partialclonefilter", "blob:none"])
        subprocess.check_call(git + ["fetch", "--no-tags", "--depth=1", "--filter=blob:none", "origin",
                                     REVISION + ":refs/heads/flashvm-sdk"])
    return repository


# EN: Return the content key for this renderer's source and build recipe.
# RU: Вернуть ключ содержимого исходников и рецепта сборки для указанного рендерера.
def build_key(renderer):
    digest = hashlib.sha256(f"{REVISION}\n{renderer}\n".encode())
    recipes = [HERE / "build_linux.sh", HERE / "prepare_sources.py",
               *sorted((HERE / "patches").glob("*.patch"))]
    recipes.extend([JSON_GLIB / "CMakeLists.txt", *sorted(JSON_GLIB.glob("*.in"))])
    recipes.extend(sorted(path for path in (JSON_GLIB / "upstream").rglob("*") if path.is_file()))
    for recipe in recipes:
        digest.update(hashlib.sha256(recipe.read_bytes()).digest())
    return f"{renderer}-{digest.hexdigest()[:20]}"


# EN: Return the native SDK prefix in cache, building once per recipe. The
# exclusive lock serializes writers and is released on exceptions or process exit.
# RU: Вернуть каталог SDK в кэше, собирая его один раз для каждого рецепта.
# Блокировка сериализует запись и освобождается при ошибке или выходе процесса.
def build_sdk(cache, renderer, jobs):
    import fcntl

    cache.mkdir(parents=True, exist_ok=True)
    profile = cache / build_key(renderer)
    prefix = profile / "sdk"
    with (cache / "build.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        manifest = prefix / "clutter3d-source.json"
        if manifest.is_file():
            return prefix
        if any(character.isspace() for character in str(cache)):
            raise RuntimeError("the managed SDK build directory must have no whitespace (upstream Autotools)")
        profile.mkdir(exist_ok=True)
        sources = profile / "sources"
        if not (sources / "clutter3d-source.json").is_file():
            with tempfile.TemporaryDirectory(dir=profile) as temporary:
                staging = Path(temporary) / "sources"
                prepare(source_repository(cache), staging, linux=True)
                staging.rename(sources)
        print(f"Building the pinned Clutter/Cogl Linux SDK ({renderer}).", flush=True)
        subprocess.check_call(["sh", str(HERE / "build_linux.sh"), str(sources),
                               str(prefix), str(jobs), renderer])
        return prefix


# EN: Print only the SDK path on stdout; write build logs and errors to stderr.
# RU: Вывести в stdout только путь к SDK, направить журнал сборки и ошибки в stderr.
def main():
    parser = argparse.ArgumentParser(description="Build the optional native Linux Clutter/Cogl SDK")
    parser.add_argument("--cache", type=Path, required=True)
    parser.add_argument("--renderer", choices=("glx", "gles2"), required=True)
    parser.add_argument("--jobs", type=int, required=True)
    args = parser.parse_args()
    if sys.platform != "linux":
        parser.error("automatic Clutter SDK build requires Linux; supply --clutter-sdk on other platforms")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    try:
        # Child Git, patch and make processes write through fd 1, too.
        with os.fdopen(os.dup(1), "w") as result:
            os.dup2(2, 1)
            prefix = build_sdk(args.cache.resolve(), args.renderer, args.jobs)
            print(prefix, file=result)
    except (OSError, RuntimeError, subprocess.CalledProcessError) as error:
        sys.exit(f"Clutter SDK: {error}\nSee flashVM/external/clutter3d/README.md for prerequisites.")


if __name__ == "__main__":
    main()
