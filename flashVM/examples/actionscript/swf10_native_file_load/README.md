# AS3 tutorial: Load a real selected local file

The [SWF window](../../../doc/LINUX_SWF_FILE_WINDOW.md) is available with FLASHVM_FILE_CHOOSER=swf and the FONTS-enabled profile; GTK3 is needed only for gtk3 mode.

[Русский](README.ru.md) · [ActionScript source](NativeFileLoadTutorial.as) · [Native Linux contract](../../../doc/LINUX_FILE_REFERENCE_LOAD.md)

This 32×32 pixel application demonstrates the actual GTK file selector and a managed ByteArray without a browser or HTTP server. The first click on the blue area opens the native chooser. For reproducible verification select a four-byte binary fixture or an empty file. On success it starts a second load from COMPLETE and cancels that retry from OPEN. The green result means the first bytes were verified and the second request did not publish data; amber indicates a dismissed chooser; red signals a failure.

## Prerequisites and build

Use Linux with SDL2, GTK 3.20+, a real X11 or Wayland session and the pinned ASC import declarations. Build the player without an HTTP provider (default is OFF; options below make that explicit):

```sh
cmake -S flashVM -B build-desktop -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_BUILD_DESKTOP_FRONTEND=ON -DFVM_PLAYER_HTTP=OFF -DFVM_PLAYER_SOCKET_HTTP=OFF
cmake --build build-desktop --target flashvm_player flashvm_frontend_local_file_test
ctest --test-dir build-desktop -R '^flashvm_native_local_file$' -V
```

From the repository root with the pinned Ruffle source checkout at `ruffle-asc` and Java available:

```sh
PYTHONPATH=flashVM/frontend/tests python3 - <<'PY'
from pathlib import Path
from native_file_load import build_imports, compile_movie
folder = Path("build-local-file").resolve()
folder.mkdir()
imports = folder / "imports"
imports.mkdir()
print(compile_movie(build_imports(Path("ruffle-asc").resolve(), imports),
                    folder / "swf", True))
PY
printf '\101\000\102\377' > build-local-file/sample.bin
touch build-local-file/empty.bin
FLASHVM_FILE_CHOOSER=gtk3 ./build-desktop/frontend/flashvm_player --no-jit build-local-file/swf/NativeFileLoadTutorial.swf
```

Repeat using `--jit`. Choose sample.bin or empty.bin in the dialog, or press Escape. The fixture accepts only these byte patterns by design; a real application would validate its own format.

## Source walkthrough

- The constructor creates a MovieClip panel and FileReference, paints the initial blue square and registers all listeners. It does not open a file automatically.
- The native mouse handler calls `browse()` once. The native host checks the gesture, lets the user choose a regular file, retains a bounded descriptor and supplies metadata and SELECT.
- SELECT checks the demonstration sizes and calls [load()](../../../doc/AVM2_FILE_REFERENCE_LOAD.md). OPEN and PROGRESS verify the event target and selected byte count. The empty file requires no nonzero progress.
- COMPLETE reads [data](../../../doc/AVM2_FILE_REFERENCE_DATA.md) with position zero; binary values 65, 0, 66, 255 are checked without string conversion.
- The listener starts another request while the old ByteArray remains referenced. OPEN cancels the retry, and EXIT_FRAME waits several frames before painting green. Any unexpected event or I/O/security error latches red.
- The native owner closes the worker and releases the retained descriptors and pins when the session ends.

## Automated native test

On an isolated X11 server with XTest and Pillow, set `FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` to that server only (do not drive a user's active desktop):

```sh
FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY=:97 python3 flashVM/frontend/tests/native_file_load.py \
  --player build-desktop/frontend/flashvm_player --ruffle ruffle-asc
```

The test builds both ASC variants and exercises binary, empty and cancelled selection in both VM modes. It checks actual rendered pixels and native/interpreter entry counters, not a mock host or a mode label. The descriptor-only CTest is independent of the window test.

Related: [FileReference lifecycle](../../../doc/AVM2_SWF10_FILE_LOAD.md), [completion C API](../../../doc/FVM_AVM2_FILE_LOAD_COMPLETE.md), [Linux worker](../../../frontend/linux/file_transfer.c).
