# Compile and bind Limbo from a Dis image

[Русский](COMPILED-INTERFACES.ru.md) · [DisVM home](README.md) · [Complete example](../lib/styxrpc/examples/disvm/embedded-interface/README.md)

A hosted 64-bit Limbo build retains the public interface of the module it implements. Build the provider once from its `.b` and `.m`, then distribute `catalogue.dis`. A client compiler using the same toolchain can read that declaration directly. The usual type checker still runs, and the usual Dis loader checks the compiled signatures at run time.

```limbo
include "catalogue.dis";

# In a function
catalogue := load Catalogue "catalogue.dis";
if (catalogue != nil) {
    answer := catalogue->add(Catalogue->Step);
}
```

Here `Catalogue`, `add` and `Step` come from the [exact public declaration](../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m). The same client can bind a compatible implementation at a path on a Styx mount. The type checker needs declarations for any other modules mentioned in the public interface. Standard runtime modules still use their own declarations. An interface larger than the format limit or a synthesized combined interface without a single source block may be omitted. [Compiler settings](../tools/limbo-bootstrap/STYX-TYPE-TABLE.md)

## Load or inspect at run time

| Operation | Interface |
| --- | --- |
| Run or bind a local image | The usual Dis process startup or typed `load Catalogue path` |
| Inspect a local instance | [`Vfsnative.moduleinfo`](module/VFSNATIVE-MODULEINFO.md) on the exact `scalarloadanchor` |
| Bind a native live service | [`Styxmodule.bind`](module/STYXMODULE-BIND.md), then typed `load Catalogue held.directory` |
| Bind an already published device module | Typed `load Catalogue path` on the mounted directory, with optional [`Styxmodule.readinfo`](module/STYXMODULE-READINFO.md) |
| Find declarations in any captured description | [`Vfsnative.moduledeclaration`](module/VFSNATIVE-MODULEDECLARATION.md), [`Vfsnative.modulesymbol`](module/VFSNATIVE-MODULESYMBOL.md) |

Load [`Styxmodule`](module/styxmodule.m) and [initialize it](module/STYXMODULE-INIT.md) before using mounted paths. The live service receives one relative image path on the request fid. [`Held.description`](module/STYXMODULE-HELD-DESCRIPTION.md) copies the exact generation's public interface. Keep the request alive through the last typed call. [`Held.close`](module/STYXMODULE-HELD-CLOSE.md) retires the generation. The snapshot remains readable locally.

A descriptor can name types beyond the implemented RPC profiles. Names are available for inspection. Typed remote calls still require supported argument and return types and the provider's advertised signatures. [Shared Styx format and C APIs](../lib/styxrpc/DIS_INTERFACE.md)

## Use an interface from another VM

Save `.module-info` with [`styxrpc-fetch-interface`](../lib/styxrpc/reference/fetch_interface.md), or use [`Styxmodule.readinfo`](module/STYXMODULE-READINFO.md) in an already mounted session. For a human-readable listing omit `--binary`. For compilation save the block with `--binary` and use `include "catalogue.module-info";`. The saved file gives the compiler constant names, types and signatures, and `load Catalogue path` binds the implementation at the selected path. [Example with an AS provider](../lib/styxrpc/examples/disvm/embedded-interface/README.md)
