# fs.open

[Русский](../ru/fs.open.md)

Open a file in the context’s filesystem and retain its native handle.

## Syntax

```actionscript
fs.open(path:String[, mode:String = "r"]):Object
```

## Parameters

- `path` — One nonempty path. Mount selection uses the context namespace. The paired movie uses paths in the tree mounted at `/`.
- `mode` — Default `"r"` reads. `"wo"` opens an existing writable file. `"rwo"` opens an existing file for read and write with a shared cursor. `"rw"` reads and appends. The native filesystem additionally accepts `"w"` to create or truncate, and `"wx"` for exclusive creation. A mounted provider can refuse modes.

## Result and errors

Returns the file object. `read(count)` returns up to 4096 bytes in an Array. `write(bytes)` takes at most 4096 integers from 0 to 255 and returns the confirmed count on success. A failed write may have written a prefix. `seek(offset, origin)` uses start `0`, current `1` or end `2`. Open for ordinary cursor I/O to seek. Call `close()` to release the descriptor. Lookup, I/O and mode errors propagate.

## Availability

FlashVM extension for AS1/AS2. Embedders publish `fs` with `fvm_filesystem_install`. In the paired player the session is mounted at `/`, so the same call uses the mounted DisVM namespace.

## Example

Create `/notes.txt` in the mounted tree before running. Trace prints the number of bytes read from the beginning, at most `64`.

```actionscript
var file = fs.open("/notes.txt", "r");
var bytes = file.read(64);
file.close();
trace(bytes.length);
```

[fs.list](fs.list.md) · [vfs.open](vfs.open.md) · [Provider guide](../../../flashVM/doc/STYX_RPC_FILESYSTEM.md) · [Implementation](../../../flashVM/src/capi/filesystem_script_c.cpp)
