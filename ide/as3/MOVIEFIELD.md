# Idevector.moviefield

[Русский](MOVIEFIELD.ru.md) · [Interface](../dis/bridge/idevector.m) · [Implementation](../dis/bridge/idevectortiming.b) · [Example](../tests/as3-library-model.b)

Include `sys.m` and `idevector.m` and load `Idevector` from `Idevector->PATH`.
The AS3 pane owner calls this synchronous Limbo function on a borrowed
checked scene document. Keep it on the owner thread. There is no I/O
request or cancellation token. Validation can parse the whole SVG.

```limbo
(value, project, rows) := vector->moviefield(doc, 1, vector->FrameRate, 1, "24");
```

Here `doc` is the current scene and frame 1 is the one-based target (1–120).
Select [FrameLabel](FRAME-LABEL.md), [FrameRate](FRAME-RATE.md) or
[FrameMinimum](FRAME-MINIMUM.md). Pass 0 for read and 1 for write.
The last argument supplies the replacement string and is ignored on read.
This call proposes 24 FPS. It returns field text, the complete SVG and
its metadata rows. Empty SVG indicates failure. On a read or a no-op
the original SVG is returned. The function leaves the document intact.
The [owner](../dis/bridge/idedeskpane-scene.b) checks the selected frame,
revision and inherited rate restrictions and records one changed result
in history. Returned strings are managed by DisVM.
