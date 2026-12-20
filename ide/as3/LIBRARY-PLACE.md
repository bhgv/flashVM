# Place a library asset

[Русский](LIBRARY-PLACE.ru.md) · [Editor](README.md) · [Pane command](../dis/bridge/idedeskpane-library.b)

Select the destination frame and a visible unlocked layer. In **Scene →
Library**, click **Place** beside a bitmap or MovieClip. Use **Clips** on
the right shelf to reach the placement menu for a bitmap or a static MovieClip.
In a detached timeline, its **Clips** menu offers the definitions available
to that clip.

For example, select frame 4 of a child timeline and place a bitmap from
the library. A held exposure becomes a new key with its existing artwork
and the additional instance. An explicit key keeps its flags and gains the
instance on top. The bitmap starts at (70, 70), sized to fit 420 × 300 without
upscaling. MovieClips start at (24, 24) with their registration dimensions.

The command checks the scene revision, displayed frame and selected layer.
Pause playback before placing. Edits that exceed the project capacity are
rejected and retain the original artwork. **Edit → Undo** and **Redo** treat
each placement as one edit. To persist a child edit, use **Clip → Apply Timeline**
and save the parent SVG.
