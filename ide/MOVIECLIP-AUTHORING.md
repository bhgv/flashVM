# MovieClip artwork, code and linkage

[Русский](MOVIECLIP-AUTHORING.ru.md) · [Vector editor](VECTOR-EDITOR.md) · [MovieClip coding exercise](tutorials/edit-movieclip-code.md)

A MovieClip definition holds shared artwork, layers, keys, labels and scripts. Each instance has its own placement and playhead. Frame scripts run with the current instance as `this`. The IDE stores the definition in the SVG project and exports it as a SWF sprite.

## Create and edit a definition

Select figures on the current layer with **Obj**, a marquee or Ctrl+click/tap. Right-click or long-tap the selection and use **В MovieClip** to create the definition or **Редактор кода AS1**, **Редактор кода AS2** or **Редактор кода AS3** to create it and open the chosen source. The first instance replaces the selection. Its rotation center starts at the middle of the original selection bounds, or at the existing center if you converted one figure with a custom center. The library name and linkage ID both start at `MovieClip1`, with subsequent numbers allocated in the document.

Each definition can keep all three source variants in the same SVG. Open a
different language from the context menu on any instance of that definition.
Accept checks the exact draft through the repository compiler. The AS3 editor
accepts a method body where `this` is a `MovieClip`. AS1 uses the numeric AS1
compiler profile. AVM1 Test and SWF export use AS1 on the clip's first frame
when that frame has no AS2 source. AS2 still runs on its authored frames.
The AS1 code runs without source-level debug markers. Open the SVG in the
AS3 editor and use **Test AS3** to execute the accepted AS3 variant in a
SWF 9 guest. Its first-frame method runs in the placed instance.
Choose **Movie → Export SWF 9 (AS3)…** on the right shelf to save the SWF 9
with the same AS3 variant. Shift-click **Export SWF** is also available.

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

In the AS3 desktop, choose **Apply** to validate and apply the source. **File → Apply and test** also opens Movie Preview and Output. A compilation error is marked in the source and preserves the previously applied script. Save the SVG project to persist the applied source.

In the AS2 desktop, **Accept**, **Ctrl+Enter** or **Ctrl+S** checks and stores up to 8192 UTF-8 bytes of source. On success, the draft closes. **Cancel**, **Esc** and the title-bar close button discard the draft.

Drag the source window by its title or maximize it with the square button in
its own title bar. This works for MovieClip source and for frame source opened
with **F9**. The drawing window keeps its position and extent.

To check a clip's code, put `trace("MovieClip started");` in its source and
choose **Test** on the right shelf. Test reads the open MovieClip drafts for
the active SVG document in worker order. It compiles those drafts into the
private playback snapshot and keeps the editor windows and their drafts open.
Use **Accept** when the source should become part of the authored clip.
An invalid draft shows the compiler diagnostic in Test Movie. Running **Test**
again on the shelf starts a fresh guest and trace log. Open **Movie → Output**
to inspect the output. [Paired Test check](tests/check_movie_test_rotation.py)

**Movie → Debug** starts a separate FlashVM context and stops at the first
AVM1 action. Its window shows the action offset, stack and locals and offers
**Pause**, **Continue**, **Step** and **Next**. The authoring debugger here steps
through AVM1 actions.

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
of the drawing bounds relative to the ruler zero. [`_rotation`](reference/en/MovieClip._rotation.md) turns the clip around its registration point.

## Create an instance from AS2

In the Library, set the MovieClip's ID to `BadgeLink`. Add the following to a [scene frame script](tutorials/edit-frame-as2.md), then run **Test** or export the SWF.

```actionscript
var badge = this.attachMovie("BadgeLink", "badge", this.getNextHighestDepth());
if (badge) {
    badge._y = 120;
}
```

`attachMovie` takes the definition's linkage ID, the new instance name and a depth on the parent. It returns the instance when the ID resolves. The exported linkage table includes MovieClips with no placed instances. See the [depth rules](../flashVM/doc/MOVIECLIP_DEPTHS.md) and [runtime method](../flashVM/src/standard/movieclip_attachment.inc#L158).

Use **Scene → Timeline** or **Scene → Library** on the right shelf of an SVG or clip editor to open the corresponding **Scene** tab. For plain SVG, **Create timeline** is available on the Timeline tab.
