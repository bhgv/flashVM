# Limboscript.symbols

[Русский](LIMBOSCRIPT-SYMBOLS.ru.md) · [DisVM debugger](DEBUGGER.md)

```limbo
include "limboscript.m";

scripts := load Limboscript Limboscript->PATH;
projection := scripts->symbols(data, name, pc, instructions);
```

In hosted DisVM, `data` is a byte array containing one Limbo `.sbl` file of
up to 4 MiB. `name` and `instructions` are the module name and instruction
count. `pc` is the zero-based logical instruction index in that module.
Use symbols from the same build as the executable. The IDE obtains these
arguments from the frozen frame's `backtrace` reply.

The return string copies a one-based line, zero-based source column,
hex-encoded UTF-8 path and function name, and a comma-separated array of
`byte-offset:hex-name` pairs. A dash denotes an absent function or set
of names. Unnamed and ambiguous frame slots are omitted. The result is
`nil` for invalid input, a different module or instruction count, or
an unavailable source location.

The caller supplies the file bytes. The service opens no files, executes no
guest code, and retains no references to the caller's array. It copies bytes
before entering the serialized source-map parser. Parsing waits in the calling
resident outside managed execution. The caller owns the returned string.

[Source catalog](LIMBOSCRIPT-SOURCES.md) · [Frame declarations](LIMBOSCRIPT-SLOTS.md) · [Module declaration](../module/limboscript.m) · [C map API](../../compiler/limbo/symbols/README.md)
