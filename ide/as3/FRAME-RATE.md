# Frame rate

[Русский](FRAME-RATE.ru.md) · [Editor](README.md) · [Duration](FRAME-MINIMUM.md) · [Playback](../dis/bridge/idedeskpane-scene.b)

On the AS3 root timeline, choose **Frame → Frame rate** on the right shelf.
Playback pauses. Enter a whole number from 1 to 60 in frames per second
and choose **Apply**. The default is 12. Enter decimal digits without
leading zeros or spaces. A rejected value leaves the dialog open for
correction. **Cancel** drops the draft. **Edit → Undo** restores the old rate.

For example, set 24 and play a 48-frame scene for two seconds.
The rate applies to playback and SWF export. A detached MovieClip gets
the parent rate when opened. To change it, return to the original scene.
Save the SVG to keep the change. [Storage contract](MOVIEFIELD.md)
