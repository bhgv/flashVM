# fs.list

[Русский](../ru/fs.list.md)

Read one page of ordinary directory entries from the context’s filesystem.

## Syntax

```actionscript
fs.list(path:String):Array
fs.list(path:String, skip:Number, limit:Number):Array
```

## Parameters

- `path` — Nonempty directory path resolved in the context namespace.
- `skip` — Number of entries to ignore before building the page. A nonnegative integer, default `0`. Supply it together with `limit`.
- `limit` — Maximum entries returned, an integer from 1 to 32. Default `32`.

## Result and errors

Returns an Array of rows `[name, lengthHigh, lengthLow, mode, directory]` in provider order. At the end it can be empty or shorter than the requested limit. Each call opens an independent enumeration. Concurrent directory changes can shift page boundaries. Invalid arguments and provider errors propagate.

## Availability

FlashVM extension for AS1/AS2. Embedders publish `fs` with `fvm_filesystem_install`. In the paired player the session is mounted at `/`, so the same call uses the mounted DisVM namespace.

## Example

Prints the size of the first page, up to `8` entries.

```actionscript
var entries = fs.list("/", 0, 8);
trace(entries.length);
```

[fs.stat](fs.stat.md) · [vfs.opendir](vfs.opendir.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_FILESYSTEM.md) · [Implementation](../../../flashVM/src/capi/filesystem_script_c.cpp)
