# Apply and test

[Русский](SCRIPT-TEST.ru.md) · [Editor](README.md) · [Implementation](../dis/app/desktop-object-source.b)

In a bound frame or MovieClip editor, choose **File → Apply and test**.
For example, put `trace("Start");stop();` on frame 1. The desktop flushes the
draft, compiles it, applies it to its owning timeline, links a snapshot
and opens Test Movie. Look for `Start` under the stage. **Close** ends the preview.

AS1 and AS2 use SWF 8. MovieClip AS3 uses SWF 9. A stale target or a
compilation failure leaves the old source intact. A later link failure leaves
the edit applied. Testing a detached clip uses its own timeline. Apply that
timeline to the parent before testing the entire scene. Save the SVG separately.

[Edit AS2](FRAME-EDIT.md) · [Load AS2](FRAME-LOAD.md) · [Save AS2](FRAME-SAVE.md) · [Clear AS2](FRAME-CLEAR.md)
