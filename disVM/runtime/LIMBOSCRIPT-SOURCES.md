# Limboscript.sources

[Русский](LIMBOSCRIPT-SOURCES.ru.md) · [DisVM debugger](DEBUGGER.md)

```limbo
include "limboscript.m";
scripts := load Limboscript Limboscript->PATH;
files := scripts->sources(data, name, instructions);
```

Pass the bytes `data` of a Limbo `.sbl` map up to 4 MiB. The exact module
`name` and original instruction count `instructions` identify a loaded image.
Pass `nil` and `0` to discover these two fields in an unloaded module's map.

The result is a bounded ASCII copy in the form `namehex count;pathhex;...`.
There is a separator after each path. The count is decimal. Names and paths
are UTF-8 bytes encoded as lowercase hex. Invalid data or a module mismatch
returns `nil`. The caller waits for the serialized parser outside managed
execution and owns the returned string. The service opens no files.

[Source positions](LIMBOSCRIPT-SYMBOLS.md) · [Module declaration](../module/limboscript.m)
