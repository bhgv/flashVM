# Linux SWF file window

[Русский](LINUX_SWF_FILE_WINDOW.ru.md) · [Local LOAD](LINUX_FILE_REFERENCE_LOAD.md) · [Local SAVE](LINUX_FILE_REFERENCE_SAVE.md) · [Independent IDE widgets](../../ide/widgets/README.md)

## Purpose

The desktop player can show its own file window using FlashVM, its existing SDL2 output and device-font support. GTK3 is optional. The same owner-thread service handles LOAD, SAVE, file lists and HTTP transfers after explicit user approval. The application cannot access the chooser movie's context or call its private bridge.

## Build and run

Enable the desktop frontend and use the normal FONTS-enabled profile, or the test profile below with a system SDL2 SDK. The supplied movie is a C byte array, so Java and ASC are needed only to rebuild the widget itself.

From the repository root:

```sh
cmake -S flashVM -B build-desktop -DFVM_BUILD_DESKTOP_FRONTEND=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs"
cmake --build build-desktop --target flashvm_player --parallel
FLASHVM_FILE_CHOOSER=swf build-desktop/frontend/flashvm_player --jit movie.swf
```

Use a normal X11 or Wayland session. For an explicit font, set FLASHVM_DEVICE_FONT to a readable supported face. With NO_FONTS, the SWF chooser is unavailable. If no device face can be registered, the trusted prompt declines to open. The GTK adapter can still be selected explicitly with FLASHVM_FILE_CHOOSER=gtk3 if the runtime is present. Leaving FLASHVM_FILE_CHOOSER unset leaves the optional file service disabled.

## Operation

- Click a directory to open it. Use the up and page buttons, PageUp/PageDown or the mouse wheel to browse.
- Click a file to select it. Ctrl+L clears the absolute path; type the path, or explicitly paste with Ctrl+V. Backspace removes a UTF-8 character.
- For a list, click individual entries to mark them. Ctrl+A selects regular files on the current page; the maximum selected count is 64.
- Enter confirms or opens a directory. Escape dismisses the window. SAVE requires an unused destination name.
- Upload has a separate confirmation showing the canonical destination and basename. Use the Upload button or Alt+U. Enter does not approve an upload.

## Ownership and limits

The host keeps user consent, filter parsing, descriptor checks, opaque tokens, worker I/O and publication policy in C. The private SWF requests a bounded directory snapshot and issues only enumerated UI commands through ExternalInterface. It runs with its own runtime, context, GC and pinned root on the SDL owner thread. It inherits the selected execution mode of the caller. The application receives only the ordinary FileReference response. The private movie is never taken from an application URL or file.

The directory view retains up to 512 entries from the first 2048 entries scanned, ten per page. It skips hidden entries, symbolic links and malformed names; manual absolute path entry is still subject to the original descriptor checks. Filters affect the listing. The directory scan is synchronous and may block on a slow filesystem. Basic UTF-8 entry and backspace are supported; a full text editing control with selection, cursor movement and IME composition is future work. Upload refuses labels over 160 bytes. This is a fixed-size X11/Wayland desktop view; mobile, physical Wayland and accessibility acceptance remain open.

## Maintenance and verification

[AS3 movie](../frontend/linux/chooser/FileWindow.as) · [Build script](../frontend/linux/chooser/build.py) · [C owner](../frontend/linux/file_chooser_swf.c) · [Directory model](../frontend/linux/chooser/directory.inc) · [Shared transfer](../frontend/linux/file_chooser_transfer.inc)

Use the same pinned ASC checkout as the [SWF10 fixtures](../tests/fixtures/avm2/swf10/run_asc_trace.py).

```sh
python3 flashVM/frontend/linux/chooser/build.py --ruffle ruffle-asc --output generated
cmp generated/file_window.inc flashVM/frontend/linux/chooser/file_window.inc
export FLASHVM_TEST_CHOOSER=swf FLASHVM_DIALOG_STATS=1
xvfb-run -a bash -c 'export FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY="$DISPLAY"; python3 flashVM/frontend/tests/native_file_save.py --player build-desktop/frontend/flashvm_player --ruffle ruffle-asc'
```

The [LOAD harness](../frontend/tests/native_file_load.py) uses the same arguments. Test both caller and dialog statistics, and compare actual output bytes. See the [host ledger](SWF_HOST_LIMITS.md) for evidence and outstanding acceptance.
