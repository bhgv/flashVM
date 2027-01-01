# Linux SWF file window

[Shared IDE and player file dialog](../../ide/as3/FILE_DIALOG.md). Detached builds can set FVM_FILE_DIALOG_SOURCES (ide/as3 directory) and FVM_FILE_DIALOG_SDK (tools/native-as3 directory). The builder accepts --controls and --sdk.

[Русский](LINUX_SWF_FILE_WINDOW.ru.md) · [Local LOAD](LINUX_FILE_REFERENCE_LOAD.md) · [Local SAVE](LINUX_FILE_REFERENCE_SAVE.md) · [Independent IDE widgets](../../ide/widgets/README.md)

## Purpose

By default the FONTS-enabled Linux desktop player shows its own file window using FlashVM, its existing SDL2 output and device-font support. GTK3 is optional. The same owner-thread service handles LOAD, SAVE, file lists and HTTP transfers using its normal file selection and cancellation events. No prior input gesture or separate upload confirmation is required. The application cannot access the chooser movie's context or call its private bridge.

## Build and run

With the desktop profile, the trusted movie and C include are compiled from the AS3 source in the build directory by the source-built native compiler. No ASC or Java runtime is required by this path.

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

- Click a directory to open it. Use the Parent button, PageUp/PageDown or the mouse wheel to browse.
- Click a file to select it. Ctrl+L clears the absolute path; type the path, or explicitly paste with Ctrl+V. Backspace removes a UTF-8 character.
- For a list, click individual entries to mark them. Ctrl+A selects regular files on the current page; the maximum selected count is 64.
- Enter confirms or opens a directory. Escape dismisses the window. SAVE requires an unused destination name.
- An application can open the picker during initialization. Upload starts when requested for a previously selected file, without another dialog.

## Ownership and limits

**Standalone application mode:** the former browser-style gesture, source-origin and upload-confirmation requirements are removed from the Linux file adapter. The ordinary picker selects input or output paths and can be cancelled. FileReference HTTP uses the configured transport without a Flash cross-domain check. Other HTTP APIs are unchanged. Run only trusted applications in this standalone mode. DisVM and its VFS will own file and access decisions in a paired deployment. The removed rules are recorded for possible review only after roadmap testing in [development notes](DEFERRED_FILE_POLICY.md).


The host keeps filter parsing, descriptor lifetime and identity checks, opaque selection tokens, worker I/O and publication in C. The private SWF requests a bounded directory snapshot and issues only enumerated UI commands through ExternalInterface. It runs with its own runtime, context, GC and pinned root on the SDL owner thread. It inherits the selected execution mode of the caller. The application receives only the ordinary FileReference response. The private movie is never taken from an application URL or file.

### Browsing and searching

The SWF presents a detailed table (name, type, exact file bytes, local modification
date/time), a two-column compact list and a six-column icon view. Click any column
heading to sort the **whole retained snapshot**, and click it again to reverse.
Directories stay first. Ties use the complete relative name; size is compared
numerically, not as text. Directory sizes are intentionally blank. With IMAGE_CODECS,
Icons previews PNG, JPEG and GIF up to 192 KiB, one visible file per idle
turn. The host reopens each relative component without following links and
checks the size and modification time. The private VM keeps the preview.
Other files retain type icons. Model previews are available in the IDE.

- Enter an absolute directory in the address field and press Go or Enter. A
  literal existing file is selected with Enter; a wildcard address opens a result
  list instead. A result always uses its complete path, never the clipped caption.
- Mask is independent of the application's FileReference filters. It updates the
  list while typing. A blank mask means any name; use `*.txt`, `file?.as`,
  `[ab]*.swf`, or `*.{as,txt}`. Subfolders enables recursive matching.
  Folders remain navigable in the ordinary non-recursive mask view.
- Absolute addresses may include glob components, e.g.
  `/home/user/projects/{demo,test}/mesh[12].{obj,stl}`. Search starts at the
  longest literal directory prefix and only traverses matching components
  (unless recursive mode is enabled). Brace alternatives are within a component.
  Patterns never run shell commands; listed symbolic links are not followed.
- Ctrl+L clears/focuses the address, Ctrl+F clears/focuses the mask, Tab switches
  the two fields, Backspace removes one UTF-8 scalar, Ctrl+V pastes, Enter
  confirms from the address or leaves the mask field. Ctrl+A selects the visible
  page in multiple-file mode while editing the address; in a text-only field it
  clears the field. Esc cancels. PageUp/PageDown move a viewport.
- Scroll the retained snapshot with the vertical track/thumb, wheel, middle
  button drag, or simultaneous two-contact drag. Single touch can tap a control;
  a two-contact gesture does not issue orphan taps.

The snapshot retains at most 512 entries from 2048 visited directory records;
recursive descent is limited to 16 levels below the base directory. The mask
holds up to 511 UTF-8 bytes, each brace match has at most 128 expansion calls,
and paths retain the existing 4096-byte limit. Exhausted scan, depth and expansion
budgets report partial results, as do inaccessible descendant directories.
Hidden entries, symbolic links and malformed names are skipped. The ordinary
FileReference transfer layer still checks selected paths. The current bounded
scan is synchronous, including live search; slow remote/local mounts can block
the standalone dialog. Background incremental scanning, cursor/selection and
IME composition, model thumbnails, resize, physical touch/Wayland
and accessibility acceptance remain open. No VFS or GTK bypass is added to the
separate DisVM IDE file browser.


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
chooser through SDL, selects the fixture file and cancels a fresh dialog. It also checks type, size and date sorting in multiple presentations, masks with bracket and brace alternatives, descendant search and wildcard paths, symbolic-link omission, wheel, middle drag, two contacts and the scrollbar via exact returned paths.
It registers the interpreter and, in a JIT-enabled build, JIT. SDL's
dummy driver covers the VM and host event boundary on a headless builder.

The [host ledger](SWF_HOST_LIMITS.md) records separate window-system and
FileReference acceptance.
