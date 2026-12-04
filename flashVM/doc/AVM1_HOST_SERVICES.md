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
resolves transfer URLs and applies consent and source policy. A filename
suggestion supplies a basename. The native host owns the actual file path and
I/O. The host supplies metadata available from its platform and reports the file
events after returning from the request.

## Use the Linux desktop chooser

GTK 3.20 or newer can provide single-file `FileReference.browse()` and
multiple-file `FileReferenceList.browse()` in the Linux standalone player.
Enable it explicitly for a windowed run with X11 or Wayland.

```sh
FLASHVM_FILE_CHOOSER=gtk3 ./flashvm_player movie.swf
```

Call `browse()` directly from a primary click or a non-repeated physical key
handler. The player accepts one chooser at a time and publishes its result on
the VM owner thread after the native response. It accepts `description` and
semicolon-separated `extension` patterns as optional filters. Selecting a
regular file exposes its basename, extension, size and modification date.
The player discards the selection paths after publishing metadata. A dismissed
chooser delivers `onCancel`. The optional chooser handles selection only.
Transfers and browser scripting still require an embedding application.
Missing GTK, a noninteractive player or an unset environment option leaves
the native service disabled.

The [native Linux regression](../frontend/tests/native_file_chooser.py) uses
GTK and XTest on a dedicated X11 display. Set
`FLASHVM_NATIVE_CHOOSER_TEST_DISPLAY` to the isolated display when running
the `flashvm_native_file_chooser_*` tests with `FVM_DESKTOP_WINDOW_TESTS` enabled.
[Linux chooser implementation](../frontend/linux/file_chooser.c)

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
| `fvm_avm1_file_list_select` | function | [include/flashvm/avm1_file_reference.h:113](../include/flashvm/avm1_file_reference.h#L113) |
| `fvm_avm1_file_select` | function | [include/flashvm/avm1_file_reference.h:104](../include/flashvm/avm1_file_reference.h#L104) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
