# Edit AS2

[Русский](FRAME-EDIT.ru.md) · [Editor](README.md) · [Implementation](../dis/app/desktop-frame-source.b)

In the AS3 scene or MovieClip timeline, select a frame and choose **Frame → Edit AS2**.
Playback pauses. The editor takes keyboard focus when its copy of the source arrives.
For example, enter `trace("Start");stop();` on frame 1. Choose **Apply** to compile
and store the script, then **Scene** to return to the timeline. Empty text removes
the script. Closing without applying lets you discard a changed draft.

Each frame holds one AS2 script across its layers, up to 8192 UTF-8 bytes.
Changing the playhead leaves the draft bound to the original frame. If that
source changed elsewhere, reopen it and reconcile your draft. Compiler errors
leave the old script intact. Undo in the scene reverses an applied edit.

Apply the clip timeline to its parent, then save the scene SVG. SWF 8 runs
these scripts. SWF 9 export skips them. MovieClip AS3 variants are separate.

[Load AS2](FRAME-LOAD.md) · [Save AS2](FRAME-SAVE.md) · [Clear AS2](FRAME-CLEAR.md) · [Apply and test](SCRIPT-TEST.md)
