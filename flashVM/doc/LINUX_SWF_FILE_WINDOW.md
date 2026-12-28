# Linux SWF file window

[Русский](LINUX_SWF_FILE_WINDOW.ru.md) · [Local LOAD](LINUX_FILE_REFERENCE_LOAD.md) · [Local SAVE](LINUX_FILE_REFERENCE_SAVE.md) · [Independent IDE widgets](../../ide/widgets/README.md)

## Purpose

By default the FONTS-enabled Linux desktop player shows its own file window using FlashVM, its existing SDL2 output and device-font support. GTK3 is optional. The same owner-thread service handles LOAD, SAVE, file lists and HTTP transfers using its normal file selection and cancellation events. No prior input gesture or separate upload confirmation is required. The application cannot access the chooser movie's context or call its private bridge.

## Build and run

With the desktop profile, the trusted movie and C include are compiled from the AS3 source in the build directory. Java/ASC are build-time tools and are not linked to the runtime.

From the repository root:

```sh
cmake -S flashVM -B build-desktop -DFVM_BUILD_DESKTOP_FRONTEND=ON \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/text-jit.defs"
cmake --build build-desktop --target flashvm_player --parallel
build-desktop/frontend/flashvm_player --jit movie.swf
```

Use a normal X11 or Wayland session. For an explicit font, set FLASHVM_DEVICE_FONT to a readable supported face. With NO_FONTS, the SWF chooser is unavailable and the default local file service is disabled. If no device face can be registered, the trusted prompt declines to open. No automatic GTK fallback occurs.

| FLASHVM_FILE_CHOOSER | Linux/X11 or Wayland |
| --- | --- |
| Unset | Default SWF dialog (requires FONTS and a device face). |
| swf | Explicit SWF dialog. |
| gtk3 | Explicit GTK adapter, only if GTK3 is available. |
| off | Disable this local file adapter. |
| Empty or unrecognized | No adapter selected. |

## Operation

- Click a directory to open it. Use the up and page buttons, PageUp/PageDown or the mouse wheel to browse.
- Click a file to select it. Ctrl+L clears the absolute path; type the path, or explicitly paste with Ctrl+V. Backspace removes a UTF-8 character.
- For a list, click individual entries to mark them. Ctrl+A selects regular files on the current page; the maximum selected count is 64.
- Enter confirms or opens a directory. Escape dismisses the window. SAVE requires an unused destination name.
- An application can open the picker during initialization. Upload starts when requested for a previously selected file, without another dialog.

## Ownership and limits

**Standalone application mode:** the former browser-style gesture, source-origin and upload-confirmation requirements are removed from the Linux file adapter. The ordinary picker selects input or output paths and can be cancelled. FileReference HTTP uses the configured transport without a Flash cross-domain check. Other HTTP APIs are unchanged. Run only trusted applications in this standalone mode. DisVM and its VFS will own file and access decisions in a paired deployment. The removed rules are recorded for possible review only after roadmap testing in [development notes](DEFERRED_FILE_POLICY.md).


The host keeps filter parsing, descriptor lifetime and identity checks, opaque selection tokens, worker I/O and publication in C. The private SWF requests a bounded directory snapshot and issues only enumerated UI commands through ExternalInterface. It runs with its own runtime, context, GC and pinned root on the SDL owner thread. It inherits the selected execution mode of the caller. The application receives only the ordinary FileReference response. The private movie is never taken from an application URL or file.

The directory view retains up to 512 entries from the first 2048 entries scanned, ten per page. It skips hidden entries, symbolic links and malformed names; manual absolute path entry is still subject to the original descriptor checks. Filters affect the listing. The directory scan is synchronous and may block on a slow filesystem. Basic UTF-8 entry and backspace are supported; a full text editing control with selection, cursor movement and IME composition is future work. This is a fixed-size X11/Wayland desktop view; mobile, physical Wayland and accessibility acceptance remain open.

## Maintenance and verification

[AS3 movie](../frontend/linux/chooser/FileWindow.as) · [Build script](../frontend/linux/chooser/build.py) · [C owner](../frontend/linux/file_chooser_swf.c) · [Directory model](../frontend/linux/chooser/directory.inc) · [Shared transfer](../frontend/linux/file_chooser_transfer.inc)

The desktop target builds the file window from AS3 with the workspace
compiler and SWL on the build host. The generated SWF and its C include
stay under `frontend/generated/chooser` in the build tree. For a separate
generation step, supply the already built `native-as3-movie` executable
from [tools/native-as3](../../tools/native-as3/README.md).

```sh
python3 flashVM/frontend/linux/chooser/build.py \
  --compiler build-desktop/frontend/native-as3/native-as3-movie --output generated
sha256sum generated/FileWindow.swf
cmake --build build-desktop --target flashvm_frontend_native_file_window
ctest --test-dir build-desktop -R '^flashvm_frontend_native_file_window_' --output-on-failure
```

With tests and a device font enabled, this smoke test drives the generated
chooser through SDL, selects the fixture file and cancels a fresh dialog.
It registers the interpreter and, in a JIT-enabled build, JIT. SDL's
dummy driver covers the VM and host event boundary on a headless builder.

The [host ledger](SWF_HOST_LIMITS.md) records separate window-system and
FileReference acceptance.
