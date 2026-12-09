# Fircompiler.compileworkspace

[Русский](FIRCOMPILER-COMPILEWORKSPACE.ru.md) · [IDE workflow](../../ide/DEBUGGER.md#navigate-limbo-source)

`compileworkspace(optimize, source, path, files)` builds a named Limbo module
from an entry buffer and optional editor copies of includes. Load
`Fircompiler` from `$Fircompiler` with `fircompiler.m` in a compiler-enabled
DisVM. The result is a Dis image and its matching SBL map.

| Argument | Meaning |
| --- | --- |
| `optimize` | `0` for direct source debugging or `1` for an optimized build. |
| `source` | Entry source as UTF-8 bytes, up to 2 MiB. |
| `path` | Logical entry path resolved in the caller's namespace. |
| `files` | An array of up to eight pairs of distinct absolute logical paths and UTF-8 buffers. Each buffer is at most 2 MiB, with up to 8 MiB total. Pass `nil` for ordinary include lookup. |

The compiler snapshots the arguments before releasing the caller's managed
admission. Keep the arguments immutable through the call. A supplied buffer,
including an empty one, takes precedence over that include's workspace file
and over SDK fallback. The entry buffer owns its own logical path. The call
waits only on the caller's resident. DisVM runs the compiler in-process and
keeps the intermediate files, Dis and symbols in memory. Additional workspace
files are resolved through the caller's VFS namespace.

The result has the same layout as `compile`. It includes a status, owned Dis
and symbol bytes on success, and a diagnostic on failure. Locations carry a
one-based line, zero-based UTF-8 byte offset, byte length, and the logical path
for an included source. The artifact and symbols are both nil on failure.

For example, if the entry buffer includes `values.m`, supply its new revision
without writing it to the workspace.

```limbo
files := array[] of {("/demo/values.m", array of byte "Start: con 73;\n")};
(status, image, symbols, message, nil, nil, nil, nil, nil, nil) :=
    compiler->compileworkspace(0, entry, "/demo/main.b", files);
```

[Module declaration](../module/fircompiler.m) · [Compiler adapter](compiler_workspace_entry.inc)
