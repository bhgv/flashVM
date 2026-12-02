# Authoring scenes in the SVG editor

[Русский](SCENE-AUTHORING.ru.md) · [Vector editing](VECTOR-EDITOR.md) · [Script lookup](SVG-FIND-OBJECT.md)

Open an SVG pane and click **Scene** in its header. The panel adds layers, a
timeline and an artwork library to the document. The drawing tools continue
to edit the selected layer at the current exposure.

## Import a picture and name it

1. Put a PNG, JPEG or single-frame GIF89a in the workspace.
2. In **Scene → Library**, click **Import**, type the workspace path and press
   **Enter**. The editor places a copy on the active visible layer and retains
   the original image bytes in the library.
3. Use **Obj** to position, scale or rotate it. **Ctrl+I** opens its instance
   ID field. For example, enter `badge` and press **Enter**.
4. **Save** records the original image bytes and the placement in the SVG.

The file read and image validation run off the display owner. Save follows any
import already in the document queue. Each image can use up to 192 KiB of
compressed data and 1,048,576 decoded pixels.

## Reuse a vector symbol

Select an editable path and choose **Library → Symbol**. Give the
definition a unique name. The selected path becomes the first instance.
Choose an entry with the arrows and use **Place** to add another instance.
Each instance has its own bounds and optional script ID. Images can be placed
again from the same library.

To replace a vector definition, select an editable replacement path and its
library entry, then choose **Update**. The replacement appears in all linked
instances while their placements and IDs remain attached to those instances.
**Delete** removes a definition once the scene's keyframes contain no
instances of it.

## Animate with layers and keys

**Layers** selects, adds, names, shows and hides tracks. **Front** and **Back**
move the selected layer one position in paint order. Hidden layers retain their
artwork.

In **Timeline**, click a frame number. Each layer holds its last key's
contents until its next key. **Copy key** makes the current contents
independently editable at another frame. **Blank key** starts an empty
exposure. **Remove key** restores the preceding hold. Frame 1 always has a key.
The arrows page through the frame numbers.

**Play** previews the authored frames at a target rate of 12 frames per second.
The preview waits for each exposure to draw. **Stop** leaves the playhead at the
shown frame. Pointer and keyboard input remain event-driven.

## Files and scripts

Ctrl+S saves a self-contained SVG. Its ordinary SVG contents display frame 1
with embedded images. The `flashvm-scene-v1` metadata holds the editable
layers, library and keys. FlashVM restores the scene from that metadata on Open.
SVG without scene data opens as a single layer. Undo and Redo include scene
edits. Names up to 64 characters follow the same rules as
[object IDs](VECTOR-EDITOR.md#object-ids).

Use [findSVGObject](SVG-FIND-OBJECT.md) from ActionScript on the display owner
to find a ready vector, image or symbol instance in the current visible
exposure. The Limbo path reader exposes the vector portion of the first frame.

A scene supports up to 8 layers, 16 definitions, 64 keys and frame numbers
1–120. The existing per-page geometry and one MiB SVG budgets also apply.
Symbol definitions hold one editable path or one bitmap. Keys use held
exposures. [Scene file implementation](dis/bridge/idevectorscene.b)
