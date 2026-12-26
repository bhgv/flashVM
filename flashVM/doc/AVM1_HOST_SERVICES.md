# SWF 8 container services

[Русский](AVM1_HOST_SERVICES.ru.md) · [SWF 1–8 compatibility](SWF8_ROADMAP.md)

An embedding application can expose selected native operations to AVM1 through
`flash.external.ExternalInterface`. It can also provide a chooser and transfer
service for `flash.net.FileReference`. Each FlashVM context starts without these
host bindings. The host decides which SWF sources and operations it accepts.

## Call an exported operation

A SWF 8 script can check the interface before contacting the container.

```actionscript
import flash.external.ExternalInterface;
if (ExternalInterface.available) {
    trace(ExternalInterface.call("hostTitle"));
}
```

The host binds [fvm_avm1_set_external_host](FVM_AVM1_SET_EXTERNAL_HOST.md) before
running the script. Its callback receives the source URL and operation name and
can return the requested title as an ordinary VM value. A rejected or unknown
method returns null in ActionScript.

To expose a script method, call `ExternalInterface.addCallback(name, receiver,
method)`. The host explicitly authorizes each name. The VM retains the receiver
and function until replaced or unbound. The container calls the registration
with [fvm_avm1_external_invoke](FVM_AVM1_EXTERNAL_INVOKE.md) on the context owner.
Namespaces in earlier SWF profiles do not expose these SWF 8 services.

## Select and transfer files

`FileReference.browse(filters)` requests a chooser. A host may accept a filter
list supplied by the script. The VM receives an opaque selection and a display
basename after the user selects a file. An `upload(url)` request carries that
selection to the host. A `download(url, defaultName)` request lets the host
ask the user to select a destination. The script can register observers with
`addListener` and remove them with `removeListener`. It reads `name`, `type`
and `size` from the last selected file. The host can also supply
`creationDate`, `modificationDate` and `creator` through
[fvm_avm1_file_select](FVM_AVM1_FILE_SELECT.md). A date is a VM Date object
when the host supplies it. Initial metadata is undefined.

A SWF can call `flash.net.FileReferenceList.browse(filters)` for a native
multiple-file chooser. The host receives [`FVM_AVM1_FILE_BROWSE_LIST`](../include/flashvm/avm1_file_reference.h#L17) and
reports the selected entries using
[fvm_avm1_file_list_select](FVM_AVM1_FILE_LIST_SELECT.md). The listener receives
the list and reads its `fileList` Array, initially empty. Each entry is an independent
FileReference and can start an upload for its own token. Cancelled or invalid
chooser results keep the previously published list.

[Bind the chooser and transport](FVM_AVM1_SET_FILE_HOST.md) and
[deliver the events](FVM_AVM1_FILE_UPDATE.md) on the context owner. The container
resolves transfer URLs and owns any authorization decisions. A filename
suggestion supplies a basename. The native host owns the actual file path and
I/O. The host supplies metadata available from its platform and reports the file
events after returning from the request.

AS3 SWF 10 adds [local file loading](AVM2_SWF10_FILE_LOAD.md) through an explicit extended setter. The legacy binding retains its original behavior. The Linux file service also implements [local SWF 10 reads](LINUX_FILE_REFERENCE_LOAD.md) independently of HTTP.

## Use the Linux desktop chooser

The [built-in SWF dialog](LINUX_SWF_FILE_WINDOW.md) provides single-file
`FileReference.browse()` and multiple-file `FileReferenceList.browse()` by
default for a FONTS-enabled windowed run on X11 or Wayland. GTK 3.20 or newer
can be selected explicitly as an alternative.

```sh
FLASHVM_FILE_CHOOSER=gtk3 ./flashvm_player movie.swf
```

Call `browse()` from the application, including initialization or an ordinary
button handler. No prior gesture is required. The player accepts one chooser at a time and publishes its result on
the VM owner thread after the native response. It accepts `description` and
semicolon-separated `extension` patterns as optional filters. Selecting a
regular file exposes its basename, extension, size and modification date.
The player discards the selection paths after publishing metadata. A dismissed
chooser delivers `onCancel`. Browser scripting requires an embedding application.
A noninteractive player or an unsupported video backend has no file window.
Set FLASHVM_FILE_CHOOSER=off to disable the local adapter. Unset selects SWF;
NO_FONTS disables the default chooser without falling back to GTK.

The [native Linux regression](../frontend/tests/native_file_chooser.py) uses
XTest and the selected SWF or GTK window on a dedicated X11 display. Set
`FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` to the isolated display when running
the `flashvm_native_file_chooser_*` tests with `FVM_DESKTOP_WINDOW_TESTS` enabled.
[Linux chooser implementation](../frontend/linux/file_chooser.c)

## Transfer files in the Linux desktop player

With a built-in HTTP provider, the standalone FileReference adapter can
transfer up to 16 MiB per file to an absolute HTTP(S) URL. Relative URLs
require an HTTP(S) movie base. There is no browser same-origin or cross-domain
gate in this adapter. Redirects are disabled for file transfers. Other HTTP
APIs retain their existing policy. Use trusted standalone applications.

Call `upload(url)` on a selected FileReference. For FileReferenceList, call
`upload(url)` on each entry. The player processes queued entries in order and
starts the transfer directly. Requests may come from `onSelect` or later
without a gesture or upload confirmation. The native selection retains the chosen regular
file's descriptor and identity. The player checks for changes before and
after reading it, then sends a multipart POST with a `Filedata` part. It
releases stale grants on subsequent selections and closes all retained grants
when the context closes. The path is never exposed to the SWF or the server.

Call `download(url, defaultName)` at any time the adapter is idle.
The Save dialog determines the destination before the network request.
The chosen directory is held open through a background download. Linux
`O_TMPFILE` stores the bytes in an unnamed file in that directory. The owner
publishes it only after the complete successful response. Publication fails
if the filesystem or process cannot link the temporary file, or if the
destination already exists. This also protects an entry created concurrently
while the download is running. Cancellation discards unpublished data.

`onOpen` signals that the worker has started. Downloads report bytes received
and uploads report the selected byte count after successful delivery.
`onComplete` follows successful upload or publication of a download.
`onHTTPError` reports failed upload HTTP responses. A failed download reports
`onIOError`. User cancellation in a native prompt reports `onCancel`.

[Grant inspection API](FVM_AVM1_FILE_LIVE_SELECTIONS.md) · [Native transfer implementation](../frontend/linux/file_transfer.c) · [Loopback native test](../frontend/tests/native_file_transfer.py)

[Implementation](../src/standard/external_interface.cpp) ·
[FileReference bindings](../src/standard/file_reference.cpp) ·
[FileReferenceList bindings](../src/standard/file_reference_list.cpp) ·
[Host regression](../tests/avm1_host_services.cpp) ·
[ActionScript ExternalInterface](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html) ·
[ActionScript FileReference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html) ·
[ActionScript FileReferenceList](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReferenceList.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `FVM_AVM1_FILE_BROWSE_LIST` | macro / define | [include/flashvm/avm1_file_reference.h:17](../include/flashvm/avm1_file_reference.h#L17) |
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:160](../include/flashvm/avm1_file_reference.h#L160) |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:151](../include/flashvm/avm1_file_reference.h#L151) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
