# Linux native FileReference.save

The [SWF window](LINUX_SWF_FILE_WINDOW.md) uses the same SAVE service on Linux with FLASHVM_FILE_CHOOSER=swf and FONTS, without GTK.

[Русский](LINUX_FILE_REFERENCE_SAVE.ru.md) · [Portable AS3 API](AVM2_FILE_REFERENCE_SAVE.md) · [Host C API](FVM_AVM2_FILE_SAVE_VIEW.md) · [Tutorial](../examples/actionscript/swf10_native_file_save/README.md)

## Architecture

An SDL desktop player using GTK3 on X11 or Wayland can opt in to local SAVE independently of HTTP. Set `FLASHVM_FILE_CHOOSER=gtk3`, with the GTK3 runtime installed. A native mouse/key gesture admits a request from a nonempty source. The owner copies the bounded snapshot within the SAVE callback, pins the receiver and later presents a native chooser. The script supplies only a suggested basename. The destination directory and basename are derived from the user's choice.

The worker opens a private unnamed regular output (Linux O_TMPFILE) in the approved directory, writes chunks of at most 64 KiB, checks cancellation, reports actual written bytes, and calls fsync before completion. The native owner publishes the descriptor-relative output using linkat, without replacing an existing entry; no VM values or paths are passed back to script. Filesystems without O_TMPFILE, missing /proc/self/fd, invalid names, a path collision, or write failures return I/O errors; no unsafe fallback. The output mode is 0600. Publication is atomic with respect to the destination name, not a guarantee of persistence across a sudden power loss (directory fsync is not implemented). The host limit is 16 MiB per snapshot.

The portable service validates SELECT, OPEN, PROGRESS and COMPLETE. The host checks cancellation before publication, discards unlinked output and releases the receiver pin on the owner thread. A successful old LOAD retains its independent descriptor/token grant; SAVE does not grant reading the new file.

## Verification

A real descriptor test (`flashvm_frontend_local_save_test`) checks binary bytes, empty files, unpublished cancellation/discard and creation of a destination by another owner after approval; pre-existing files are never replaced. The companion load test remains independent. The [native GTK harness](../frontend/tests/native_file_save.py) builds two ASC variants and exercises binary/empty output, dismissing the chooser and cancelling from OPEN, both execution modes. It checks pixels, native execution statistics and actual output bytes. Use a dedicated test X11 display; physical Wayland and other platform adapters require separate acceptance.

[Request routing](../frontend/linux/file_chooser_requests.inc) · [Worker snapshot](../frontend/linux/file_save_worker.c) · [Owner delivery/publication](../frontend/linux/file_chooser_transfer.inc) · [Descriptor primitives](../frontend/linux/file_transfer.c).
