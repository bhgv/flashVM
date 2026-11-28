# file.moduleInfo()

[Русский](STYX_RPC_FILE_MODULEINFO.ru.md) · [Implementation](../src/styxrpc/module_info.c#L274) · [Guide](STYX_RPC_MODULE_INFO.md)

## Syntax and parameters

```actionscript
file.moduleInfo()
```

`file` is an open Styx file handle from [the VFS](STYX_RPC_OS.md). Use an ordinary handle to a readable `.dis` image or raw `.module-info` file, or a handle holding a mounted Dis module directory. Pass no arguments. The raw-image form checks the file length and reads the footer and its bounded block by offset. Keep the source unchanged during the operation.

## Result and errors

Returns a new Object with `name`, `source` and [symbol](STYX_RPC_INFO_SYMBOL.md), or `undefined` for an image or module without published metadata. An unsupported handle or argument fails validation. Malformed data and cancelled reads raise an exception.

## Lifetime and blocking

This call performs positioned I/O. The ordinary script cursor remains in place. It can block on the peer and detects [asinc task](ASINC_VFS.md) cancellation. Cancellation retires a raw file's native handle. Release the script handle with `close()`. A previously returned snapshot remains usable.

## Example

```actionscript
var file = vfs.open("/catalogue.dis");
var info = file.moduleInfo();
var closed = file.close();
```

[Example module declaration](../../lib/styxrpc/examples/disvm/embedded-interface/catalogue.m) · [Complete example](../../lib/styxrpc/examples/disvm/embedded-interface/README.md)
