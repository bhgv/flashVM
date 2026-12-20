# Frame label

[Русский](FRAME-LABEL.ru.md) · [Editor](README.md) · [Duration](FRAME-MINIMUM.md) · [Implementation](WorkspaceDialog.as3)

In an AS3 scene or MovieClip timeline, select the frame, then choose
**Frame → Frame label** on the right shelf. Opening the field pauses playback.
Enter a name and choose **Apply**. The first character must be an ASCII
letter or underscore. The rest can also include digits, hyphens and dots.
Names are case sensitive and limited to 64 characters. Each timeline has
its own names. An empty field removes the current label.

For example, name frame 1 `Launch` and frame 3 `Arrival`. Moving a key
from frame 2 to frame 3 leaves both names on their original frames.
A duplicate or invalid name keeps the prompt open. **Cancel** discards the
input. **Edit → Undo** reverses one applied change. If the scene or frame
changed during entry, cancel and reopen the field. Apply a detached clip
to its parent before saving the SVG. [Storage contract](MOVIEFIELD.md)
