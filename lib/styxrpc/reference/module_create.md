# styxrpc_module_create

[Русский](module_create.ru.md) · [API](../include/styxrpc/module.h) · [Source](../src/module.c) · [Guide](../MODULES.md)

`StyxRpc::serve`

```c
StyxRpcStatus styxrpc_module_create(const StyxRpcModuleSpec *spec, StyxRpcModule **out);
```

## Contract

Pass a named spec with one to sixteen exports, zero to sixteen variable cells, an optional channel registry and optional control files. Keep callback contexts, the registry and control descriptor alive until every using server has retired. A successful call copies names and descriptors to the new image in `out`. Invalid declarations or allocation failure return `STYXRPC_INVALID` and preserve `out`. Serve the image as the context of `styxrpc_module_tree` on an owner thread.

## Typed cells

For Int32, zero `typed` and supply the `value` callbacks. For `big` or
`string`, zero `value` and supply `typed.kind`, `typed.context` and
`typed.load` and/or `typed.store`. The module copies each descriptor.
Keep its application context alive until module destruction. A NULL
callback removes the corresponding permission.

`load(context, bytes, capacity, &used)` copies one complete value and
returns its actual byte count. `store(context, bytes, size)` borrows a
validated value frame. Each callback returns 1 on success or 0 on
refusal. The callback borrows temporary buffers until it returns.
Call on the server's owner and synchronize other users of the context.

[Scalar encoding](module_refs.md) · [Runnable C publication](../tests/module_ref_scalar.inc)
