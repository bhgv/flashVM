# Authoring scenes in the SVG editor

[Русский](SCENE-AUTHORING.ru.md) · [Vector editing](VECTOR-EDITOR.md) · [Script lookup](SVG-FIND-OBJECT.md)

Each SVG editor opens with its own floating **Scene** palette for layers,
the timeline, the library and movie controls. Drag its title bar to make
room for drawing. The palette stays above its SVG window and closes with it.
The drawing tools edit the selected layer at the current exposure.

**Library** shows each definition on its own row, with its name and type.
Scroll with the wheel or the header arrows. Select a row to use **Place**,
**Edit** or the other controls for that definition.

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

## Reuse a symbol

Select an editable path and choose **Library → Symbol**. Give the
definition a unique name. The selected path becomes the first instance.
Choose an entry with the arrows and use **Place** to add another instance.
Each instance has its own bounds and optional script ID. Images can be placed
again from the same library.

To replace a vector definition, select an editable replacement path and its
library entry, then choose **Update**. The replacement appears in all linked
instances while their placements and IDs remain attached to those instances.
**Delete** removes a definition once the scene's keyframes contain no
instances of it and other symbols hold no references to it.

To turn several objects into one linked instance, put them in the current
exposure of a visible layer and choose **Library → Group**. Enter a unique
name. The new group can contain paths, images and other symbols. **Place**
adds an instance of the whole group. An ID and a button action belong to the
outer placement. To update a group, select its library entry and choose
**Update** on a layer with the replacement artwork. Every instance uses the
updated artwork, including instances inside other groups.

To edit a vector or group definition directly, select it in **Library** and
click **Edit** on its name. The same drawing pane shows the definition in its
own coordinates. Select **Done editing symbol** to return to the scene.
Committed edits update the linked instances and can be undone.

## Animate with layers and keys

**Layers** lists the scene's tracks vertically, with the frontmost on top.
Click a name to select that layer. The **Visible** and **Lock** columns act
on their own row. **Front** and **Back** move the selected layer one position
in paint order. Hidden layers retain their artwork.

A layer controls which artwork appears and in what stacking order. The
**Timeline** controls when that artwork appears. Its vertical list shows the
selected layer's frames with keys, held exposures, labels and AS2 markers.
Click a row to move the playhead. The wheel and header arrows scroll the list.

Choose **Grid** to see all layers against the horizontal frame ruler.
Click a cell to select its layer and frame together. Drag along the ruler to
scrub the active layer and drag a key to retime it. The ruler arrows page
through frames. The wheel and footer arrows scroll the layer rows. Choose
**List** to return to the same layer and playhead in the vertical view.

In the grid, a filled square marks a populated key and a hollow square marks
a blank key. Each layer holds the last key until its next one. **Copy key** makes
the current contents independently editable at another frame. **Blank key**
starts an empty exposure. **Remove** restores the preceding hold.
Frame 1 always has a key.

For motion between keys, place a library instance and assign it an ID. Copy its
key to a later frame and move, scale or rotate the copy. Return to the earlier
key and click **Tween**. The two placements must have the same instance ID and
definition in the same layer. The interval interpolates position, scale and
rotation along the shorter arc. Editing an intermediate pose adds a key. The
blue line under the affected cells marks the tween span.

**Play** previews the frames at the [movie's configured rate](#set-the-movie-timing).
The preview waits for each exposure to draw. **Stop** leaves the playhead at the
shown frame. Pointer and keyboard input remain event-driven.

**Lock** protects a layer's artwork and keys from editing while keeping the
layer visible. **Unlock** restores editing. Both actions are saved in the SVG.

Use **Shape** on an earlier key to change editable path geometry between
keys. Match named paths by ID or place unnamed paths in the same order.
The editor interpolates matching controls directly and samples corresponding
contours by length when their segment counts differ. The two paths need
corresponding open or closed subpaths. Playback and SWF export use the same
intermediate shapes.

### Move or duplicate a key

Drag a filled or hollow key square to a cell without a key in the same layer.
Hold **Ctrl** before starting the drag to duplicate the key, including the
first key of a layer. To reach another page, hold the pointer just beyond
the frame cells on the same row until the ruler turns, then go to the desired
cell. A green outline marks an available cell and a red outline marks a
protected one. **Esc** cancels the drag.

The transferred key carries its artwork, instance IDs, stop and tween flags.
After the drop, each tween connects to the following key in the resulting
order. Movie labels and ActionScript stay at the frame numbers on the ruler.
**Ctrl+Z** and **Ctrl+Y** undo and redo the operation and show the restored
playhead if it crosses a page.

### See the adjacent frames

Turn on **Onion** in **Scene → Timeline** when drawing a new pose. The
previous frame appears in translucent red and the next in translucent blue.
Matching marks on the frame ruler identify both exposures. The overlay samples
visible layers, including bitmaps and motion between keys. Objects held from
the same key as the current frame are drawn once. Zoom moves the overlays
with the page, and the drawing and selection tools still act on the current
exposure.

Each editor has its own **Onion** toggle. **Play** and **Movie → Test** suspend
the overlay until editing resumes. Save and Export SWF use the authored scene.

## Name a frame

Select a frame in **Scene → Timeline** and click **Label**. Enter a unique
name and press **Enter**. A purple mark under the frame number identifies the
label and the status row shows its name. Names are case-sensitive and use the same
characters as [object IDs](VECTOR-EDITOR.md#object-ids), up to 64 characters.

Open **Label** again to rename the frame. Clear the field and press **Enter**
to remove the label. Undo and Redo cover either edit. A label belongs to the
movie timeline and can mark a held frame beyond the last key.

For example, name the destination frame `intro` and use
`_root.gotoAndStop("intro");` from another frame or a mouse handler.
`gotoAndPlay("intro")` resumes playback from that label. Both the in-editor
test and the exported SWF use the labels saved in the SVG scene.

## Set the movie timing

In **Scene → Movie**, click the **FPS** value and enter a whole number from
1 to 60. Click **Frames** to set the minimum playback length from 1 to 120
frames. A value of `0` restores automatic length. The Frames button shows
the actual length and the chosen minimum or **Auto**.

A longer minimum holds the last exposure of each layer through the end of
the movie. Keys, labels, frame scripts and button targets can extend the
movie past the minimum. For example, 24 FPS and a minimum of 48 frames
produce at least two seconds per full pass. **Enter** applies a setting,
and **Undo** and **Redo** restore previous and later values.

The SVG stores the settings for **Play**, **Movie → Test** and **Export SWF**.
Older SVG scenes open at 12 FPS with automatic length.

## Add a button and export

1. Select the artwork in **Obj** mode. In **Scene → Movie**, choose
   **Button**, enter a frame number from 1 to 120 or an existing label, and
   press **Enter**. The field resolves a label to its current frame number.
   **Clear link** removes the action from that placement.
2. To wait for interaction, select an exact key on a visible layer and click
   **Timeline → Stop key**. The timeline marks that stop with `!`.
3. Use **Movie → Test** or **Ctrl+Enter** to run from frame 1 in the Test Movie window.
   Clicking linked artwork jumps to the target frame and pauses there.
   **Exit test** or **Esc** returns to the previous editing frame.
4. Choose **Movie → Export SWF**, browse to the destination folder and enter
   an unused name ending in `.swf`. The dialog defaults to **CWS (zlib)**.
   Select **FWS (uncompressed)** to save without compression. Press **Save**
   to export and keep the SVG as the editable project.

Export takes the current revision, including queued edits. A separate worker
builds the whole movie before opening the destination in exclusive-create mode.
It writes a standalone SWF 8 with a 1000×600 stage and the
[configured playback timing](#set-the-movie-timing).
Visibility, paint order, named placements, tween poses, labels, stops and button
releases carry over. Images retain their encoded bytes. SWL stores paths as SWF DefineShape3
records. A solid opaque brush made of simple contours with the same winding
uses separate shape layers for overlapping pieces. The layers retain their
cubic controls and share one placement. Other compound fills use the bounded
boundary solver, which retains holes and keeps the original contours when it
cannot resolve a path. SWL converts cubic
contours to quadratic segments and derives edge deltas from absolute positions rounded to twips. An I/O error
after creation can leave a partial new file. The assembled movie is limited to 4 MiB before compression.
Shape records use the same packed bytes in both dispatch modes.

## Run a script on a frame

1. Select a frame in **Scene → Timeline**, then press **F9** or choose
   **Scene → Movie → Edit AS2**. The frame editor supports multiline
   text, syntax coloring, selection and local Undo and Redo.
2. Choose **Apply** to check and attach the draft. A compiler error shows
   the line when available and keeps the draft open. **Cancel** or **Esc**
   discards the draft. An accepted edit is one scene Undo item. Applying
   empty text clears the action. A gold mark under the frame number indicates
   accepted ActionScript.
3. Choose **Apply & Test** or press **Ctrl+Enter** in the frame editor
   to check the draft and run the changed movie. You can also use
   **Movie → Test**, **Build → Test** on the right shelf, or **Ctrl+Enter**
   on the page to open the **Test Movie**
   window and click its stage. Move, resize or maximize the playback window
   using its frame. The **Output** button and **Movie → Output** both open
   the `trace()` log. A frame action runs after its placements are ready.
   The test uses an in-memory SWF of the queued revision in a separate
   FlashVM context and thread with its own timeline, object names and
   globals. The desktop receives completed frames and trace output while
   the guest works. Test Movie and its output window each have their own
   placement worker. The editable playhead and artwork stay at the prior
   revision. Close the test
   window or use **Exit test** to stop its guest. Build and execution failures
   appear in the test window.
4. Press **Ctrl+S** on the page to save the SVG with its frame code.
   **Movie → Export SWF** produces a standalone movie from the same revision.

**Load AS2** checks and imports a UTF-8 file from the workspace. **Save AS2**
copies the accepted source to a new path. **Clear AS2** removes the action as
a scene edit. In the frame editor, **Ctrl+S** is a shortcut for **Apply**.

For example, name a root-level placement `hero.card` and attach this code
to a frame where it is visible:

```actionscript
_root["hero.card"]._x = 30;
_root.stop();
```

The frame compiler accepts the portable [AS2 View](../compiler/as2/view/README.md)
profile, including property assignments and timeline calls. It supports
one source file of up to 8 KiB per frame and up to 32,767 compiled action
bytes per file. A frame can contain a script with no new artwork. Apply, test
and export reuse successful AVM1 blocks for identical source bytes during
the desktop session. For an uncached frame from a frozen SVG, the Limbo
compiler service decodes the saved hex to the exact UTF-8 bytes before
compilation. The build reuses checked blocks across scene and MovieClip
frames and passes their hex directly to SWL. Export validates its complete
revision before creating the destination.

Test, Debug and Export share the same scene linker. Test takes a snapshot of
the open MovieClip source drafts along with the active SVG document. The
detached compiler overlays their first-frame source on its private scene model
before it submits the frozen plan to the paired Limbo service. The service
uses [SWL](../linker/swl_link_scene.md) to link the tags in memory and return
the SWF. Test and Debug use FWS. Export writes CWS by default and supports FWS
explicitly. [MovieClip source and Test](MOVIECLIP-AUTHORING.md#apply-a-script)

**Debug → Start** on the right shelf opens the scene debugger. You can change
tabs in the Scene window and scroll the workspace while the movie is paused.
Click beside an executable source line to set a breakpoint. An outlined
marker shows a pending request and fills when the guest confirms it. Click
again to clear it. A line with no executable action shows a diagnosis and
the pending marker disappears. **Continue** resumes execution and **Step**
advances to the next mapped action.
[Paired debugger check](tests/check_movie_debug_session.py)

Each build samples a MovieClip timeline once, including when both the
library linkage and an instance use it. Each variant keeps its own
registration point and shares the frame actions, labels and transitions.
Frames that hold the previous artwork still emit their labels and scripts.

## Editable SVG and object names

Ctrl+S saves a self-contained SVG. Its ordinary SVG contents display frame 1
with embedded images. The `flashvm-scene-v1` metadata holds the editable
layers, library, keys, timeline labels, button links and exact frame source bytes.
FlashVM restores them on Open.
SVG without scene data opens as a single layer. Undo and Redo include scene
edits. Names up to 64 characters follow the same rules as
[object IDs](VECTOR-EDITOR.md#object-ids).

Use [findSVGObject](SVG-FIND-OBJECT.md) from ActionScript on the display owner
to find a ready vector, image or symbol instance in the current visible
exposure. The Limbo path reader exposes the vector portion of the first frame.
In an exported SWF the instance ID is its name on the containing timeline.

A scene supports up to 8 layers, 16 definitions, 64 keys and frame numbers
1–120. Expanded artwork follows the existing per-page geometry and one MiB
SVG budgets. [Scene validation](dis/bridge/idevectorscene.b) ·
[Scene planner](as2/desktop-paired-swf-movie.as) · [Movie check](tests/check_scene_movie.py) ·
[Scene lists check](tests/check_scene_lists.py) ·
[Test playback](../flashVM/src/core/movie_debug/player_preview_worker.cpp) ·
[Maximized SVG shelf Test](tests/check_movie_test_maximize.py) ·
[Frame editor](as2/desktop-paired-svg-frame-editor.as) ·
[Frame script check](tests/check_scene_actions.py)
