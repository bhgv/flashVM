# Update a MovieClip from the scene

[Русский](LIBRARY-UPDATE.ru.md) · [Editor](README.md) · [Pane command](../dis/bridge/idedeskpane-library-update.b)

In the root SVG scene, stop playback and select a frame and a visible,
unlocked layer containing the replacement artwork. Open **Scene → Library**
and click **Update** on the MovieClip row. The command copies the selected
layer's exposure, including library placements and any sampled tween.

Update replaces the first key of the MovieClip's first layer. A static
MovieClip receives a one-key timeline. Its slot, linkage ID, registration
size and script profiles are retained. The scene and other clips continue to
reference the same definition, so every instance uses the updated artwork.

For example, select the layer with the new artwork for `Badge` and click
**Update** on `Badge`. The artwork may place other library assets. The IDE
refuses the edit if any of them references `Badge`, including through a group
or another MovieClip. **Undo** and **Redo** restore or reapply the whole
replacement. Save the root SVG to persist it.
