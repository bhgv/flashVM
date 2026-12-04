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

## Select and transfer one file

`FileReference.browse(filters)` requests a chooser. A host may accept a filter
list supplied by the script. The VM receives an opaque selection and a display
basename after the user selects a file. An `upload(url)` request carries that
selection to the host. A `download(url, defaultName)` request lets the host
ask the user to select a destination. The script can register observers with
`addListener` and remove them with `removeListener`. It reads `name`, `type`
and `size` from the last selected file.

[Bind the chooser and transport](FVM_AVM1_SET_FILE_HOST.md) and
[deliver the events](FVM_AVM1_FILE_UPDATE.md) on the context owner. The container
resolves transfer URLs and applies consent and source policy. A filename
suggestion supplies a basename. The native host owns the actual file path and
I/O. The standalone player has no built-in browser scripting adapter or file
chooser/transfer provider. FileReferenceList, file dates, creator, and optional
extended upload arguments are open.

[Implementation](../src/standard/external_interface.cpp) ·
[FileReference bindings](../src/standard/file_reference.cpp) ·
[Host regression](../tests/avm1_host_services.cpp) ·
[ActionScript ExternalInterface](https://open-flash.github.io/mirrors/as2-language-reference/flash/external/ExternalInterface.html) ·
[ActionScript FileReference](https://open-flash.github.io/mirrors/as2-language-reference/flash/net/FileReference.html)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_avm1_external_invoke` | function | [include/flashvm/avm1_external.h:44](../include/flashvm/avm1_external.h#L44) |
| `fvm_avm1_set_external_host` | function | [include/flashvm/avm1_external.h:35](../include/flashvm/avm1_external.h#L35) |
<!-- source-links:end -->
