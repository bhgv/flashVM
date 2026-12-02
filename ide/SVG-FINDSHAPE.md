# Idevector.findshape

[Русский](SVG-FINDSHAPE.ru.md) · [Naming objects](VECTOR-EDITOR.md#object-ids) · [Live ActionScript objects](SVG-FIND-OBJECT.md)

Use `findshape` to read the geometry and style of a named object from a parsed SVG.
Include [`idevector.m`](dis/bridge/idevector.m) and load the module using
`Idevector->PATH`. The paired IDE terminal resolves this name in the installed
package.

```limbo
findshape: fn(doc: ref Document, id: string): ref Shape;
```

| Parameter | Meaning |
| --- | --- |
| `doc` | Document returned by `Idevector->parse`. The caller owns it. |
| `id` | Exact case-sensitive SVG `id` with no leading `#`. |

The result is a borrowed immutable `Shape` from the document's current path
array. `nodes` describes its ordered path in logical page units. `color`,
`width` and `fill` describe its style. An absent ID, an empty ID or a nil
document returns `nil`. The lookup reads local data without file I/O, channel
messages or waiting for a frame.

Copy [find-shape.bs](dis/examples/vector/find-shape.bs) to the workspace with the
saved drawing. In **Build → Term**, give the script the path and name.

```sh
./find-shape.bs drawing.svg hero.sprite
```

The script imports the file, finds the object and prints its path command count.
It reports unreadable files, rejected SVG and missing IDs separately. The lookup
returns immutable path data that belong to this Dis process.
[Implementation](dis/bridge/idevectorids.b)
