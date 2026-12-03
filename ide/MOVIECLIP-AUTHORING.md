# MovieClip artwork, code and linkage

[Русский](MOVIECLIP-AUTHORING.ru.md) · [Vector editor](VECTOR-EDITOR.md) · [Illustrated lessons](tutorials/README.md#library)

A MovieClip definition in an SVG project holds shared artwork and optional AS2 source. Each instance has its own placement and runs the script with its own MovieClip as `this` on entry to its first frame. The IDE stores the definition in the SVG project and exports it as a SWF sprite.

## Create and edit a definition

Select figures on the current layer with **Obj**, a marquee or Ctrl+click/tap. Right-click or long-tap the selection and use **В MovieClip** to create the definition or **Редактор кода** to create it and open its script. The first instance replaces the selection. Its registration point starts at the top-left corner of the original selection bounds. The library name and linkage ID both start at `MovieClip1`, with subsequent numbers allocated in the document.

| Action | Effect |
|---|---|
| Double-click or double-tap the name, or press **Place** | Adds an independent instance to the current layer and frame. Move it with **Obj**. |
| **Edit** | Opens the shared artwork in local coordinates. **Done editing symbol** returns to the Stage. All instances use the updated artwork. |
| **Code** | Opens or raises the movable editor for this definition. The source is shared by all instances. |
| **Rename** | Changes the displayed name. |
| **ID** | Changes the case-sensitive string used in `attachMovie`. Update any code that passes the old ID. |
| **Delete** | Removes an unused definition. Remove its placements from all keys and references from other definitions first. |

Library names and linkage IDs can be up to 64 characters. They start with a letter from A–Z or a–z, or an underscore. The remaining characters can also include digits, hyphens and dots. The **ID** tool on the drawing pane sets the instance name used by its parent script.

## Apply a script

**Apply** or **Ctrl+S** in the code window checks and stores up to 8192 UTF-8 bytes of source. **Apply & Test** or **Ctrl+Enter** also runs the current scene. Compilation errors appear in the code window and leave the previous applied source in place. Close the window with **Close**, **Ctrl+W**, or **Esc**. Save the SVG project to persist the applied source.

This script changes the active instance's rotation and, if the definition contains an object named `left`, moves that child by eight pixels within the clip.

```actionscript
this._rotation = 30;
if (this.left) {
    this.left._x = this.left._x + 8;
}
```

See the [MovieClip dimensions](../flashVM/doc/MOVIECLIP_NAMED_PROPERTIES.md) and [SWF timeline behavior](../flashVM/doc/SWF_MOVIECLIP_TIMELINE.md) for more instance properties and timeline operations.

## Create an instance from AS2

In the Library, set the MovieClip's ID to `BadgeLink`. Add the following to a [scene frame script](tutorials/edit-frame-as2.md), then run **Test** or export the SWF.

```actionscript
var badge = this.attachMovie("BadgeLink", "badge", this.getNextHighestDepth());
if (badge) {
    badge._y = 120;
}
```

`attachMovie` takes the definition's linkage ID, the new instance name and a depth on the parent. It returns the instance when the ID resolves. The exported linkage table includes MovieClips with no placed instances. See the [depth rules](../flashVM/doc/MOVIECLIP_DEPTHS.md) and [runtime method](../flashVM/src/standard/movieclip.cpp#L801).
