# vfs.moduleInfo(proxy)

[Русский](STYX_RPC_VFS_MODULEINFO.ru.md) · [Implementation](../src/styxrpc/module_import.c#L232) · [Guide](STYX_RPC_MODULE_INFO.md)

## Syntax and parameters

```actionscript
vfs.moduleInfo(proxy)
```

`proxy` is a live Object returned by [module loading](STYX_RPC_LIVE_DIS.md). `os.moduleInfo(proxy)` is an alias. The call reads the optional description of the exact module directory already held by that object.

## Result and errors

Returns a fresh Object with `name`, `source` and [symbol](STYX_RPC_INFO_SYMBOL.md), or `undefined` when no description was published. Wrong arity, unrelated objects and unloaded proxies fail argument validation. A malformed response or cancelled read raises a bridge exception.

## Lifetime and blocking

Call on the current FlashVM execution owner. The Styx operation can wait for the peer. An [asinc task](ASINC_VFS.md) can cancel the read. Keep `proxy` live during acquisition. The returned Object is a local snapshot and can be kept after [unload](STYX_RPC_UNLOAD.md).

## Example

```actionscript
var info = vfs.moduleInfo(proxy);
```

[Example module declaration](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Complete example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
