# AS3 tutorial: Write a native local file with FileReference

The [SWF window](../../../doc/LINUX_SWF_FILE_WINDOW.md) is the default in the FONTS-enabled profile; GTK3 is needed only for gtk3 mode.

[Русский](README.ru.md) · [Source](NativeFileSaveTutorial.as) · [Linux host contract](../../../doc/LINUX_FILE_REFERENCE_SAVE.md)

Build a Linux desktop player with the text-jit profile, SDL2 and FONTS. No HTTP provider is required. Compile the document class as SWF 10 with pinned ASC declarations; the [native test harness](../../../frontend/tests/native_file_save.py) can do this automatically:

```sh
cmake --build build-desktop --target flashvm_player flashvm_frontend_local_save_test
ctest --test-dir build-desktop -R '^flashvm_native_local_save$' -V
# Use a dedicated X11 display, e.g. one started by Xvfb:
FLASHVM_TEST_CHOOSER=default FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY=:91 python3 \
  flashVM/frontend/tests/native_file_save.py \
  --player build-desktop/frontend/flashvm_player --ruffle ruffle-asc
```

For manual operation start a compiled movie with `flashvm_player --jit NativeFileSaveTutorial.swf` (or `--no-jit`). The 32x32 panel is deliberately small for exact pixel checks. Click top-left for four binary bytes (hex 41 00 42 FF), bottom-left for an empty file, or top-right to cancel after OPEN. Enter a new destination name `snapshot.bin` in the chooser; it must not already exist. Escape dismisses the chooser.

The constructor installs listeners, with no request before user input. The click builds the ByteArray, moves its cursor and invokes [save](../../../doc/AVM2_FILE_REFERENCE_SAVE.md). It clears the original buffer after return, demonstrating the snapshot. SELECT verifies the selected name and exact size. OPEN is delivered only after selection; cancellation here fences the pending worker. PROGRESS verifies exact total and monotonic received count. COMPLETE paints green only on valid order; a cancelled chooser or fenced worker is amber. Errors turn red. The native test checks the actual file contents, not only the script's color.

The host creates a private temporary file and publishes it only after successful write. Existing files are never overwritten. See the [limits and worker contract](../../../doc/LINUX_FILE_REFERENCE_SAVE.md) before using a filesystem without O_TMPFILE support.

The automated test also compiles a variant that calls the same save method during initialization with no physical mouse/key input. It exercises 20 scenarios across both ASC variants and execution modes.
