# MovieClip artwork, code and linkage

[Русский](MOVIECLIP-AUTHORING.ru.md) · [Vector editor](VECTOR-EDITOR.md) · [Illustrated lessons](tutorials/README.md#library)

A MovieClip definition holds shared artwork, layers, keys, labels and AS2 source. Each instance has its own placement and playhead. Frame scripts run with the current instance as `this`. The IDE stores the definition in the SVG project and exports it as a SWF sprite.

## Create and edit a definition

Select figures on the current layer with **Obj**, a marquee or Ctrl+click/tap. Right-click or long-tap the selection and use **В MovieClip** to create the definition or **Редактор кода** to create it and open its script. The first instance replaces the selection. Its rotation center starts at the middle of the original selection bounds, or at the existing center if you converted one figure with a custom center. The library name and linkage ID both start at `MovieClip1`, with subsequent numbers allocated in the document.

| Action | Effect |
|---|---|
| Double-click or double-tap the name, or press **Place** | Adds an independent instance to the current layer and frame. Move it with **Obj**. |
| **Edit** | Opens the shared timeline and artwork in local coordinates. **Back** restores the enclosing timeline and playhead. |
| **Code** | Opens or raises the movable editor for frame one. The source is shared by all instances. |
| **Rename** | Changes the displayed name. |
| **ID** | Changes the case-sensitive string used in `attachMovie`. Update any code that passes the old ID. |
| **Delete** | Shows each key or definition that uses the MovieClip. **Remove All & Delete** removes those placements and the definition as one Undo item. |

Library names and linkage IDs can be up to 64 characters. They start with a letter from A–Z or a–z, or an underscore. The remaining characters can also include digits, hyphens and dots. The **ID** tool on the drawing pane sets the instance name used by its parent script.

## Edit the clip timeline

After **Edit**, use **Layers** and **Timeline** to add tracks, create keys, set labels, and preview the animation. MovieClips inherit the Stage FPS and have their own length. **F9** or **Movie → Edit AS2** edits the selected frame. Use **В MovieClip** on a local selection to make a nested definition. **Back** returns one level.

A figure converted to a MovieClip keeps its **Movie → Button** action on the timeline where the action was assigned. Use **Test** on the Stage when a click needs to reach the Stage. Test within a clip runs its own timeline. The SVG cover shows its visible first exposure.

## Apply a script

**Apply** or **Ctrl+S** in the code window checks and stores up to 8192 UTF-8 bytes of source. **Apply & Test** or **Ctrl+Enter** starts the selected MovieClip in Test. Compilation errors appear in the code window and leave the previous applied source in place. Close the window with **Close**, **Ctrl+W**, or **Esc**. For an edited draft, choose **Apply & Close**, **Discard**, or **Keep Editing**. **Apply & Close** waits for compilation and preserves the draft if it fails. Save the SVG project to persist the applied source.

Drag the source window by its title or maximize it with the square button in
its own title bar. This works for MovieClip source and for frame source opened
with **F9**. The drawing window keeps its position and extent.

To check a clip's code, put `trace("MovieClip started");` in its source and
choose **Apply & Test**. The first run opens **Test Output** with a build status.
Once the clip runs, the message appears there. The scene's **Test** uses the
same output window. Pick **Movie → Output** to reopen the last output after
closing it. The next test starts a new log.

This script rotates the active instance around its registration point. If the definition contains an object named `left`, it moves that child by eight pixels within the clip.

```actionscript
this._rotation = 30;
if (this.left) {
    this.left._x = this.left._x + 8;
}
```

See the [MovieClip dimensions](../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.md) and [SWF timeline behavior](../flashVM/doc/SWF_MOVIECLIP_TIMELINE.md) for more instance properties and timeline operations.

The exported clip's `_x` and `_y` give the position of its registration point in
the parent timeline. The IDE's **X** and **Y** fields still give the top-left
of the drawing bounds relative to the ruler zero. Use
[`_rotation`](reference/en/MovieClip._rotation.md) for portable SWFs.
[`_rotate`](reference/en/MovieClip._rotate.md) is the FlashVM spelling for the
same property.

## Create an instance from AS2

In the Library, set the MovieClip's ID to `BadgeLink`. Add the following to a [scene frame script](tutorials/edit-frame-as2.md), then run **Test** or export the SWF.

```actionscript
var badge = this.attachMovie("BadgeLink", "badge", this.getNextHighestDepth());
if (badge) {
    badge._y = 120;
}
```

`attachMovie` takes the definition's linkage ID, the new instance name and a depth on the parent. It returns the instance when the ID resolves. The exported linkage table includes MovieClips with no placed instances. See the [depth rules](../flashVM/doc/MOVIECLIP_DEPTHS.md) and [runtime method](../flashVM/src/standard/movieclip.cpp#L801).
