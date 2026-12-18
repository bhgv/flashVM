# findSVGObject

[Русский](SVG-FIND-OBJECT.ru.md) · [Naming objects](VECTOR-EDITOR.md#object-ids) · [Saved geometry in Limbo](SVG-FINDSHAPE.md)

`findSVGObject` resolves a named SVG path to a live `MovieClip` in the
paired desktop's ActionScript owner context.

```actionscript
var clip = _root.findSVGObject(1, "hero.sprite");
if (clip) {
    var depth = clip.getDepth();
}
```

| Parameter | Meaning |
| --- | --- |
| `slot` | Number of the paired desktop's SVG pane, from 1 to 8. The SVG given at startup with `--document` uses slot 1. |
| `id` | Exact case-sensitive SVG `id` with no leading `#`. |

The call returns the ready clip or `false` for an unknown name, missing pane
or a path that is still being prepared. It reads the current projection
synchronously and performs no I/O. The pane owns the clip. Resolve the name
again after a geometry edit, a pane rebuild or reopening the file. The editor
writes document geometry to SVG independently of runtime clip properties.

Use the call from ActionScript linked into the desktop SWF. Build an owner
extension in a copy of the development package with `--script source.as` on
[`build_paired_view.py`](build_paired_view.py) and the existing AS2, FIR and SWL
tool paths. The same-context
[reopen check](tests/paired-object-id.as) shows a call made after the
dispatcher has received the document. The
[implementation](as2/desktop-paired-svg-object.as) resolves the current pane
and path within the display owner.
