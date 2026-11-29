# Styxmodref.capturelocaltyped

[Русский](capturelocaltyped.ru.md)

[Reference guide](../STYX-MODULE-REFS.md) · [Declaration](../../module/styxmodref.m#L61) · [Implementation](../../limbo/styxmodref.b#L86)

```limbo
capturelocaltyped: fn(path: string, writable, kind: int): ref Cell;
```

Open and retain the exact scalar publication of the local owner. Include
`sys.m` and `styxmodref.m` and [initialize](init.md) the loaded adapter.

| Argument | Meaning |
| --- | --- |
| `path` | Canonical `mounted/<image>/.var/<export>`, relative to the issuer's attachment. |
| `writable` | `0` to request read-only, `1` to request read/write. |
| `kind` | `Styxmodref->Int`, `Styxmodref->Big` or `Styxmodref->String`. |

The call can wait for the issuer. It checks file extent, rights and
exact Qid. It returns an owned Cell. A missing path, mismatch, a denied
open, cancelled wait or unavailable service raises an exception. Use
[Cell.close](close.md) after the last operation. Keep one active user of
each positioned Cell.

```limbo
label := refs->capturelocaltyped("mounted/demo.dis/.var/label", 0, Styxmodref->String);
current := label.readstring();
label.close();
```

[Other owner](capturetyped.md) · [Cell.readstring](readstring.md) · [C wire port](../../../lib/styxrpc/reference/module_ref_port.md)
