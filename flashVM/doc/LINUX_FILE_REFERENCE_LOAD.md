# Linux FileReference local reads

The same C service also supports the [SWF file window](LINUX_SWF_FILE_WINDOW.md) by default with FONTS, without GTK. The following GTK instructions apply only to the GTK adapter.

[Русский](LINUX_FILE_REFERENCE_LOAD.ru.md) · [SWF 10 API](AVM2_SWF10_FILE_LOAD.md) · [Native tutorial](../examples/actionscript/swf10_native_file_load/README.md)

A standalone application often needs to import data, sound, images or other assets from an ordinary file without running a browser or an HTTP server. FlashVM's Linux desktop adapter uses its bundled SWF dialog or the explicit GTK option. It registers the [extended file host](FVM_AVM1_SET_FILE_HOST_EX.md) with the LOAD capability. Interpreter and JIT both call the same VM C API and native worker service.

## Enable the adapter

Build the optional desktop player with `FVM_BUILD_DESKTOP_FRONTEND=ON`, an SDL2 SDK and graphics profile; GTK 3.20+ must be installed at runtime. Select it explicitly in the environment for an X11 or Wayland session:

```sh
FLASHVM_FILE_CHOOSER=gtk3 ./build-desktop/frontend/flashvm_player --jit movie.swf
```

Use `--no-jit` for the interpreter. Explicit gtk3 mode is disabled if GTK is missing or the video driver is unsupported. Unset FLASHVM_FILE_CHOOSER selects SWF with FONTS. Use off to disable the adapter. No HTTP transport is required for a local read. Upload/download require a configured HTTP provider.

## Architecture and ownership

- The ActionScript `browse()` call can be initiated by code without any prior native input. The Linux chooser captures one regular-file descriptor using `O_NOFOLLOW` and verifies the identity observed during selection. The host retains only a bounded token, basename, source identity and descriptor, not a path.
- `load()` receives the live selection token. An expired token is declined; the source string can be different, empty or absent. The descriptor is duplicated into a bounded FIFO after validation and the VM receiver is pinned. Repeated local reads of the same approved descriptor do not require a separate upload prompt. They fail if the inode, length or timestamps have changed.
- The worker uses positional reads in at most 64 KiB chunks, checks cooperative cancellation and snapshot identity, and accumulates at most 16 MiB in the existing transfer worker. No VM objects cross threads. Empty files are valid. The selected size is also subject to the VM's ByteArray limit.
- The owner loop delivers OPEN, monotonic byte progress with the selected total, and then [fvm_avm2_file_load_complete](FVM_AVM2_FILE_LOAD_COMPLETE.md). It detaches the old serial before delivering COMPLETE, while retaining the worker buffer and receiver pin through the copy. A listener can queue another read. CANCEL fences late replies; pending native work is cancelled and joined before its storage is released.
- Read errors, descriptor mutation or VM rejection never deliver partial data as COMPLETE. The host uses IO_ERROR for accepted reads that fail. Worker cancellation is cooperative, not hard realtime interruption; an unresponsive filesystem may delay join. The host closes original grants when selections expire or playback ends.

## Limits and tests

The shared service retains at most 64 selection grants and 64 queued transfers plus one active slot. Native files over 16 MiB may still expose metadata through browse but cannot be loaded by this adapter. Symlinks and non-regular files are rejected. These are current descriptor and buffering implementation limits, independent of the SWF 10 API gate. Other OS adapters and AIR filesystem APIs remain separate work. Removed authorization rules are recorded in [development notes](DEFERRED_FILE_POLICY.md).

The [descriptor regression](../frontend/tests/native_file_local.c) exercises real files without HTTP or a window. The [native SWF regression](../frontend/tests/native_file_load.py) builds the tutorial with pinned ASC declarations and drives either chooser through real X11 input on an isolated display. It checks rendered colors, execution counters, empty and binary file reads, dismissal and cancellation of a reentrant retry. X11 is not Wayland or physical-device certification.

## Related implementation

- [Shared owner and selection slots](../frontend/linux/file_chooser.c), [request queue](../frontend/linux/file_chooser_requests.inc), [owner delivery](../frontend/linux/file_chooser_transfer.inc)
- [Descriptor and worker implementation](../frontend/linux/file_transfer.c), [private transfer contract](../frontend/linux/file_transfer.h), [shared worker](../frontend/common/transfer.c)
- [Host policy ledger](SWF_HOST_LIMITS.md), [SWF 8 host services](AVM1_HOST_SERVICES.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm2_file_load_complete` | function | [include/flashvm/avm1_file_reference.h:136](../include/flashvm/avm1_file_reference.h#L136) |
<!-- source-links:end -->
