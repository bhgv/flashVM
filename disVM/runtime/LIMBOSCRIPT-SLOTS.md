# Limboscript.slots

[Русский](LIMBOSCRIPT-SLOTS.ru.md) · [DisVM debugger](DEBUGGER.md)

```limbo
include "limboscript.m";
scripts := load Limboscript Limboscript->PATH;
slots := scripts->slots(data, name, pc, instructions);
```

Use a `.sbl` byte array `data` up to 4 MiB from the same build. Provide
the exact module `name`, original count `instructions` and zero-based logical
instruction `pc`. The result copies frame declarations as `offset:kind:namehex;...`.
Offsets count bytes from the frame base and names are lowercase UTF-8 hex.
The kinds `w`, `b`, `r` mean word, byte or real. An `a` prefix before these
letters indicates a numeric array. `p` means a reference and `-` means no
supported comparison type.

The caller selects unique declarations before compiling a condition. An
invalid map or location, no declarations or a result above the projection
limit returns `nil`. The caller waits for the serialized parser. The
service copies input and output and holds no application frame.

[Conditional breakpoints](debugger/break-if.md) · [Module declaration](../module/limboscript.m)
