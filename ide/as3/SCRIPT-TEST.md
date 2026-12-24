# Apply and test

[Русский](SCRIPT-TEST.ru.md) · [Editor](README.md) · [Implementation](../dis/app/desktop-object-source.b)

In a bound frame or MovieClip editor, choose **File → Apply and test**.
For example, put `trace("Start");stop();` on frame 1. The desktop flushes the
draft, compiles it, applies it to its owning timeline, links a snapshot
and opens Test Movie. Look for `Start` under the stage. **Close** ends the preview.

AS1 and AS2 use SWF 8. MovieClip AS3 uses SWF 9. A stale target or a
compilation failure leaves the old source intact. A later link failure leaves
the edit applied. Testing a detached clip uses its own timeline. Apply that
timeline to the parent before testing the entire scene. Save the SVG separately.

## Debug a MovieClip

1. Right-click a figure in the scene and choose **Edit AS1**, **Edit AS2** or **Edit AS3**.
2. Enter the first-frame script and press **F5**. The desktop applies the draft
   and opens **Debug Movie** at the first executable source line.
3. Use **F11** to step and **Source** on the debug toolbar to see the compiled
   source. In the matching editor, press **F2** on a line to toggle a breakpoint.
   **F5** continues a stopped movie to the next breakpoint.
   **Shift+F5** closes the session.

For AS1, enter `var value = 40;` on line 1, `value = value + 2;` on line 2
and `trace(value);` on line 3. For AS3, use `var value:Number = 40;` on
line 1. Set a breakpoint on line 3 during the initial stop and continue.
Step over the line and check **Output** for `42`.

An AS1 launch prefers the AS1 variant when a MovieClip has both AVM1 scripts.
An AS2 launch prefers AS2. AS3 launches use the AS3 variant in a SWF 9 scene.


## Switch between sources of the same movie

Open a frame script from **Frame** or a figure script from its context menu.
The editors for that scene share one window. Each tab keeps its own draft and
undo history. Select a frame tab to seek to its frame. Select a figure tab to
seek to its frame and select that instance, including an instance inside a clip.
The **×** in the title closes the selected source. The SVG window remains
available for selecting figures and opening code from their context menus.

After a standalone AS3 build succeeds, open files that contributed to its SWF
also share a window. Build and Debug from a dependency tab use the entry file.

## Debug a frame on a timeline

Select a frame in **Scene → Timeline** and open the **Frame** menu on the
right shelf. Use **Edit AS2**, **AS1 → Edit AS1** or **AS3 → Edit AS3**.
The same menu can load, save or clear the selected dialect. The saved source
belongs to the frame number on that timeline. Each dialect has its own source.

Enter the script and press **F5** for Debug Movie. The movie starts at its
beginning and pauses at the first executed source line. **File → Apply and
test** runs it without the debugger. Apply a detached clip timeline to its
original scene before saving the whole SVG.

[Edit AS2](FRAME-EDIT.md) · [Load AS2](FRAME-LOAD.md) · [Save AS2](FRAME-SAVE.md) · [Clear AS2](FRAME-CLEAR.md)
