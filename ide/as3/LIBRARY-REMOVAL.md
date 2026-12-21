# Delete a MovieClip

[Русский](LIBRARY-REMOVAL.ru.md) · [Editor](README.md) · [Pane command](../dis/bridge/idedeskpane-library-removal.b)

Open the root SVG scene and select **Scene → Library → Delete** on a MovieClip
row. Close any open editors for that MovieClip before starting the review.

The review lists each group or timeline key with direct instances of the
definition. Timeline entries include the layer, frame and instance count.
The list includes hidden and locked layers and keys in other MovieClips.
Use **Previous** and **Next** to review additional pages.

**Cancel** or **Esc** returns to the scene without changing it. **Remove &
Delete** deletes the definition and the listed instances in a single edit.
If the scene revision changed during review, open **Delete** again to see the
current instances. **Edit → Undo** restores the definition and all removed
instances. **Redo** repeats the deletion. Save the SVG to persist the edit.
