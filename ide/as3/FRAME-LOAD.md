# Load AS2

[Русский](FRAME-LOAD.ru.md) · [Editor](README.md) · [Implementation](../dis/app/desktop-frame-source.b)

On a scene or MovieClip frame choose **Frame → Load AS2**. The suggested
workspace path is `/frame-N.as2` for one-based frame N. For example, enter
`/Draft.as2` containing `stop();` and choose **Load**. The desktop reads
1–8192 bytes of UTF-8 and checks the source with the project compiler before
replacing the accepted script. A read or compiler error keeps the dialog
open for correction. Cancel to leave the frame unchanged. Reopen the
dialog if the timeline changed. Undo reverses an import. Apply a detached
clip, then save the parent SVG to persist it.

[Edit AS2](FRAME-EDIT.md) · [Save AS2](FRAME-SAVE.md) · [Clear AS2](FRAME-CLEAR.md) · [Apply and test](SCRIPT-TEST.md)
