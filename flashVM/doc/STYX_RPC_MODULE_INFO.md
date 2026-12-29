# Inspect a compiled Dis module from FlashVM

[Русский](STYX_RPC_MODULE_INFO.ru.md) · [Live loading](STYX_RPC_LIVE_DIS.md) · [Named ADT arguments](STYX_RPC_NAMED_ADT.md)

A current hosted Limbo build retains the public module declaration in `.dis`. Use it to find constants, ADTs, type aliases, fields and function prototypes at run time. A description is a snapshot containing Limbo source and a name index. Once copied into an AS2 Object, it is usable after the underlying file is closed or the module proxy is unloaded.

| Choose | When |
| --- | --- |
| [`vfs.moduleInfo(proxy)`](STYX_RPC_VFS_MODULEINFO.md) | Read the exact generation bound by [live `file.load()`](STYX_RPC_LIVE_DIS.md) or a mounted module loader |
| [`file.moduleInfo()`](STYX_RPC_FILE_MODULEINFO.md) | Inspect an opened raw `.dis` or a captured `.dis` module directory |
| [`fvm_styxrpc_dis_info`](STYX_RPC_DIS_INFO_C.md) | An embedding host already has the compiled image bytes |

```actionscript
var file = vfs.open("/catalogue.dis");       // Open the image from the configured Styx mount.
var proxy = file.load();                     // Bind the compiled callable interface.
var info = vfs.moduleInfo(proxy);            // Copy that generation's description.
var step = info.symbol("Step");              // Find the declared constant by name.
var entry = info.symbol("Entry");            // entry.declaration describes the Limbo ADT.
var answer = proxy.add(step.value);          // 84 with the example provider.
var closed = file.close();                   // Close the opened VFS file.
var unloaded = os.unload(proxy);             // Retire the live proxy after the call.
```

This example assumes the provider and its description are available. See [`info.symbol(name)`](STYX_RPC_INFO_SYMBOL.md) for missing entries and constant representations. The named methods and constants in the snippet come from [`Catalogue: module`](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m). A native DisVM owner runs the compiled code. FlashVM can use a local DisVM companion over a Unix connection or a network peer over Styx TCP. The memory-inspection API also works without a connected companion. All require the FlashVM build option [`FVM_ENABLE_STYXRPC`](../cmake/StyxRpc.cmake).

The declaration documents the public Limbo API. Call admission uses the checked RPC types and signatures. An arbitrary indexed declaration can be read even when the gateway cannot call a method that uses its type. [Shared wire format and C SDK](../../lib/styxrpc/DIS_INTERFACE.md) · [Runnable paired tests](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
[Fetch descriptions for compilation and reading](../../lib/styxrpc/reference/fetch_interface.md) · [Limbo types in AS2](../../compiler/as2/view/LIMBO-VALUES.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_styxrpc_dis_info` | function | [include/flashvm/styxrpc_module.h:120](../include/flashvm/styxrpc_module.h#L120) |
<!-- source-links:end -->
