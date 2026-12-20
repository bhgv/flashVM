# Minimum frames

[Русский](FRAME-MINIMUM.ru.md) · [Editor](README.md) · [Rate](FRAME-RATE.md) · [Labels](FRAME-LABEL.md)

On an AS3 root or MovieClip timeline choose **Frame → Minimum frames**
on the right shelf. This pauses playback. Enter a decimal integer from
0 to 120 without spaces or leading zeros. Choose **Apply**. The default
0 follows authored content. A smaller minimum preserves later keys,
[labels](FRAME-LABEL.md) and frame scripts. The cursor moves to the last
frame if its previous position disappears.

For example, set a minimum of 17 and put a label on frame 10. Reset the
minimum to 0. With no later content, the timeline ends at 10.
Invalid input leaves the field open. **Cancel** drops the draft.
**Edit → Undo** restores the previous minimum. In a separate MovieClip
window use **Clip → Apply Timeline** before saving the parent SVG.
[Storage contract](MOVIEFIELD.md) · [Clip merge](../dis/bridge/idevectorlibrary.b)
