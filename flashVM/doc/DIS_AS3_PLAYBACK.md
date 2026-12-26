# DisVM → FlashVM · Build and play an AS3 application

[Русский](DIS_AS3_PLAYBACK.ru.md) · [Project format](../../ide/compileproject.md) · [AVM2 fixtures](../tests/fixtures/avm2/README.md)

## 1. Build the two runtimes together

Use a Linux checkout with a C/C++ toolchain, Bash, CMake, Ninja, Git and Python 3. Allow the initial dependency fetch if required by CMake. From the repository root, choose a fresh build directory. Set `FVM_BUILD_JOBS` to reduce memory use on smaller machines (default 4).

```sh
FVM_BUILD_JOBS=2 bash flashVM/scripts/check_dis_as3_playback.sh "$PWD/build-paired"
```

The [script](../scripts/check_dis_as3_playback.sh) builds Coco/R, FIR, the linker and AS2 View from this checkout, then supplies their paths to DisVM. The [Limbo worker](../../ide/dis/examples/as3-project/main.b) compiles project snapshots into SWF 9. FlashVM consumes the exported files with the text-jit profile. The processes have independent heaps. This test needs neither a window nor a Styx server.

## 2. Repeat only playback and inspect the result

```sh
ctest --test-dir build-paired/player --no-tests=error -V -R '^flashvm_avm2_native_project_'
```

Expect both `flashvm_avm2_native_project_interpreter` and `flashvm_avm2_native_project_jit` to pass. Their suffix selects the DisVM mode. The [driver](../../disVM/runtime/test_as3_project_playback.py) exercises FlashVM twice inside each test. Check the log for zero native entries in interpreter mode and positive counts for compiled movies in JIT mode. The [desktop test](../tests/avm2_desktop_toolbar.cpp) samples the rendered right rail, opens a menu, switches menus and clicks outside. A missing runtime or skipped movie gives no evidence of playback.

## 3. Keep the compiler output

CTest removes its temporary exports. To inspect the compiler alone, give the [project check](../../disVM/runtime/test_as3_project.py) a **new** directory. Repeat with `--no-jit` and another directory for the interpreter.

```sh
python3 disVM/runtime/test_as3_project.py "$PWD/build-paired/dis/disvm" \
    flashVM/tests/fixtures/avm2/project --jit "$PWD/project-out"
python3 - <<'PY'
from pathlib import Path
lines = Path("project-out/Document.paths").read_text(encoding="ascii").splitlines()
assert lines[0] == "PATHS1"
for line in lines[1:]:
    print(bytes.fromhex(line).decode("utf-8"))
PY
```

A regular build exports selected UTF-8 paths encoded as hexadecimal, one per line in project order. Compare them with the `ABC1` path and source pairs in `Document-debug.sources`. Avoid publishing debug snapshots containing private code. An optional SWC argument after the output directory enables the library fixture. See [host limits](SWF_HOST_LIMITS.md) for coverage.
