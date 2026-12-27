# SWF 9 scenes, Stage and AS3 events

See also: [SWF 10 SampleDataEvent](AVM2_SWF10_SAMPLE_DATA_EVENT.md) · [ShaderEvent](AVM2_SWF10_SHADER_EVENT.md).

[Русский](AVM2_SCENES_EVENTS.ru.md) · [Roadmap](SWF9_COMPLETION.md)

## Scenes and labels

FlashVM reads the root `DefineSceneAndFrameLabelData` tag (86) and ordinary
`FrameLabel` tags (43). Tag 86 stores zero-based offsets. Loading checks record
extents, UTF‑8 and frame ranges. Scene order follows the timeline even when
the source records are unordered. [Tag decoder](../src/swf/scene_labels.cpp)

| API | Behaviour |
| --- | --- |
| `MovieClip.currentScene`, `MovieClip.scenes` | Snapshot the current scene and all scenes. Without named scenes there is one unnamed range. |
| `Scene.name`, `Scene.numFrames`, `Scene.labels` | Readonly scene name, frame count and array of labels. Editing the array leaves the movie timeline intact. |
| `MovieClip.currentFrame`, `MovieClip.totalFrames`, `MovieClip.framesLoaded` | The current frame is one-based within the scene. The two counts cover the complete clip. The importer keeps the whole movie in memory. |
| `MovieClip.currentLabels` | A fresh array for the active scene. `FrameLabel.name` and `FrameLabel.frame` are readonly. Frame numbers are one-based within the scene. |
| `MovieClip.currentLabel`, `MovieClip.currentFrameLabel` | The most recent label in the timeline and the label exactly at the current frame respectively. Return `null` when absent. |
| `new FrameLabel(name:String, frame:int)` | Create an independent record with a name and a frame number. |
| `gotoAndPlay(frame, scene)`, `gotoAndStop(frame, scene)` | A number is relative to the named or active scene. A string names a label. Label lookup without a scene covers the movie. An unknown scene, missing label or out-of-range number raises `ArgumentError` #2109. |
| `nextScene()`, `prevScene()` | Select the first frame of the adjacent scene and resume playing. At the ends, select the beginning of the current named scene. The selected frame takes effect on the next tick. |

`addFrameScript` keeps its absolute zero-based indices. Reading snapshots,
looking up labels and invoking scripts share the current execution budget.
[Frame resolution](../src/avm2/timeline_scenes.cpp) · [Snapshots](../src/avm2/timeline_scene_values.cpp)

## Stage and delivery

`DisplayObject.stage` returns the stable `Stage` of the context movie while
the object is on its display tree. A detached object returns `null`. A
descendant's `root` identifies its movie root. The document's `parent` is the
Stage, and the Stage's own `root` is the Stage. The host supplies
`stageWidth`, `stageHeight` and `frameRate`. The Stage's `width` and `height`
measure content bounds. Adding and removing children changes those bounds.
AS3 can set `scaleMode`, `align`, `quality`, `showDefaultContextMenu`
and `mouseChildren`. With `mouseChildren` set to `false`, the Stage
receives pointer targeting in place of its children.
The document starts as the first Stage child. Stage supports direct reads,
insertion, removal, reordering and transfer through the ordinary display-list
methods. Host ticks, rasterization and input visit the same ordered tree.
Reading `Stage.textSnapshot` raises `IllegalOperationError #2071`.
The restricted setters defined on Stage raise the same error.
These include dimensions, visibility, transforms, masks, filters and
the other inherited setters exercised by the Player 9 Stage fixture.
[Stage binding](../src/avm2/stage.cpp) · [Player 9 fixture](../tests/fixtures/avm2/demo/Player9StageMembersMovie.as)

| API | Behaviour |
| --- | --- |
| `new Event(type:String, bubbles:Boolean = false, cancelable:Boolean = false)` | Create an event with a public name. A new event has null `target` and `currentTarget`. |
| `new EventDispatcher(target = null)` | Create an independent dispatcher. An optional supported `IEventDispatcher` supplies the public target and display ancestors. Allocate the listener table on first registration. |
| `addEventListener`, `removeEventListener` | Capture and target registrations are distinct. Strong subscriptions retain their functions. Weak subscriptions allow collection. Higher priorities run first, then registration order. |
| `EventPhase` | `CAPTURING_PHASE`, `AT_TARGET` and `BUBBLING_PHASE` give the three unsigned phase values used by `eventPhase`. [Phase values](../src/avm2/abc_ids.h#L97) |
| `hasEventListener(type)`, `willTrigger(type)` | Query the recipient, or query the recipient and its ancestors. |
| `dispatchEvent(event)` | Capture runs from Stage to the parent, then the target, then bubble in reverse when enabled. The path is retained across scene edits by listeners. Redispatch uses a fresh instance. Return `false` when the default is prevented. |
| `clone()` | Native events copy their public payload, type, bubbles and cancelable flags into a fresh object. Target, current target, dispatch phase and cancellation start in their initial state. Mouse stage coordinates are derived from the new target when present. |
| `stopPropagation()`, `stopImmediatePropagation()` | Stop dispatch to further objects. The second method also skips the remaining listeners at the current object. |
| `preventDefault()`, `isDefaultPrevented()` | Mark and read cancellation. `preventDefault` applies to cancelable events. |

Native `ENTER_FRAME`, `FRAME_CONSTRUCTED`, `EXIT_FRAME` and
`LoaderInfo` events deliver at the target. Stage receives the three frame
events with the active movie and `RESIZE` when the host viewport changes
in `noScale`.
Dispatch uses the owner's existing GC and execution budget.
[Dispatch and phases](../src/avm2/events.cpp) · [Listener table](../src/avm2/loader_events.cpp)

A delegated dispatcher retains its supplied target. Its own listeners run
at the target phase and see that object as `target` and `currentTarget`.
The target's ancestors receive capture and bubble callbacks and retain
their own `currentTarget`. `hasEventListener` checks the dispatcher's
registrations. `willTrigger` also checks the delegated target and ancestors.
An incompatible target raises TypeError #1034.
[Delegation fixture](../tests/fixtures/avm2/demo/DispatcherTargetMovie.as)

On the canonical movie tick, a frame broadcast takes a snapshot of its
receivers. It visits the active display tree, Stage and then live subscribers
outside the tree. Each receiver is visited once, even if a callback moves it.
These events use `EventPhase.AT_TARGET`. A broadcast subscription leaves
its receiver collectible. A `useWeakReference` registration also leaves
the listener function collectible.
[Frame subscriptions](../src/avm2/frame_subscriptions.cpp) ·
[Weak edges](../src/gc/common/weak_object.cpp)

### Preparing a stage image

`Stage.invalidate()` requests a `RENDER` broadcast at the next fresh stage
presentation. Repeated calls before presentation produce one event per
subscriber. Live display objects with subscriptions receive their own
nonbubbling, noncancelable event, including retained objects outside the
display tree. If a listener invalidates the Stage again, the next
presentation handles that request.

The host calls [`fvm_stage_prepare_render`](../include/flashvm/stage.h#L118) before it draws or captures the
live Stage. Frame and input callbacks have finished by that point. A
presenter can move cached pixels without running AS3. The native Build
and Debug check resolves `stage` on an authored display subclass.
[Host API](FVM_STAGE_PREPARE_RENDER.md) ·
[Source-built test](../tests/fixtures/avm2/demo/StageRenderMovie.as)

### Fullscreen

The SDL player exposes the monitor dimensions through `fullScreenWidth`
and `fullScreenHeight`. Set `displayState` to `"fullScreen"` from a
native mouse or keyboard handler. Programmatic events do not grant entry.
The host must confirm a mode change before Stage reports it. Escape and
`displayState = "normal"` return to windowed mode. FullScreenEvent is
delivered at the next presentation boundary. Navigation keys remain
available in fullscreen and text input is disabled.

Set `fullScreenSourceRect` before entering to scale part of Stage.
It preserves the Stage dimensions visible to AS3 and maps the pointer
back into the source rectangle. Each dimension must be at least one
logical pixel. The value is copied on assignment and read. Setting it
to null in windowed mode uses the usual Stage layout.
[Bind the window](FVM_STAGE_SET_FULLSCREEN_HOST.md) ·
[Poll the presentation](FVM_STAGE_SYNC_FULLSCREEN.md) ·
[AS3 fixture](../tests/fixtures/avm2/demo/Player9FullscreenMovie.as)

### Stage clock and button menus

`Stage.frameRate` sets the playback clock shared by the Stage and its
children. The parameter accepts 0.01–1000 frames per second and an assignment
of NaN leaves the current rate in effect. The SDL and paired Styx players read
the clock after owner callbacks. Hosts can choose a fixed rate with the
desktop player's `--fps` option.
[Host clock](FVM_STAGE_GET_FRAME_RATE.md) ·
[Clock fixture](../tests/fixtures/avm2/demo/StageFrameRateMovie.as)

A `SimpleButton` with `trackAsMenu` enabled can take a held pointer as
it enters its hit area from Stage or another menu button. It paints its
pressed state and can receive the click when the pointer is released there.
A normal button keeps its capture during the same drag. The fixture checks
visible up, over and down art using a separate hit state.
[Button fixture](../tests/fixtures/avm2/demo/Player9ButtonMenuMovie.as)

## Player 9 display constants

The 48 constants belong to `ActionScriptVersion`, `BitmapDataChannel`,
`BlendMode`, `CapsStyle`, `JointStyle`, `LineScaleMode`, `StageAlign`,
`StageDisplayState`, `StageQuality` and `StageScaleMode`.
Static imports and `getDefinitionByName` share class identity. Computed keys
can read constants. Assigning to a constant raises `ReferenceError` #1074.

`DisplayObject.blendMode` reads and writes the same selector the renderer
uses for PlaceObject3. An invalid name raises `ArgumentError` #2008. Stage
accepts `StageAlign` and `StageScaleMode`. `Stage.quality` accepts the four
Player 9 `StageQuality` strings without regard to case and reads their
uppercase names. Invalid values leave the policy unchanged. The setting
uses the native stage renderer's existing quality options. Full-screen control
and exact quality-dependent pixel parity remain open.
[AS3 source check](../tests/fixtures/avm2/demo/ScaleGridMovie.as) · [Native quality policy](STAGE_QUALITY.md#fvm_stage_set_quality)

## Display list lifetime

| Change | Events |
| --- | --- |
| `addChild`, `addChildAt` | `ADDED` bubbles from the inserted child. Entry into Stage delivers `ADDED_TO_STAGE` to each object in the subtree, with capture and target phases. |
| `removeChild`, `removeChildAt` | `REMOVED` bubbles through the old parent before unlinking. Leaving Stage delivers `REMOVED_FROM_STAGE` to each object in the subtree, with capture and target phases. |
| Reparenting | Sends `REMOVED` and `ADDED`. A move within the same Stage preserves stage membership. Reordering within a parent emits neither event. |
| Authored placements | The native frame records added and removed identities. Leading explicit removals in a forward frame deliver before `ENTER_FRAME`. The remaining notifications deliver before `FRAME_CONSTRUCTED` and frame scripts. The old path serves removal, and an unchanged placed identity emits no event. |
| `Loader` content | The child is constructed before its `ADDED` and before `LoaderInfo.INIT`. Unload delivers removal before clearing the old content and sending `LoaderInfo.UNLOAD`. |

Callbacks may edit the display list. Calling `removeChild` or `removeChildAt`
for the same child from its own removal event raises Error #2094. If the
listener catches it, the original removal can complete. A nested move of the same child can
complete the edit, and the outer operation rechecks its parent when the
callback returns. An authored removal is delivered after unlinking, so
the target's live `parent` and `stage` reflect the new tree at that point.
[Script edits](../src/avm2/display_events.cpp) · [Authored frames](../src/avm2/timeline_events.cpp) · [Loader](../src/avm2/loader.cpp)

## Frame navigation order

Navigation updates the selected frame immediately. A seek from `ENTER_FRAME`
or an early authored removal handler constructs the target frame after
`ENTER_FRAME` delivery and before the normal timeline advance. Its script
runs in display tree order. A seek from `FRAME_CONSTRUCTED` runs after
previously queued scripts and before `EXIT_FRAME`. A seek from
`EXIT_FRAME` constructs the frame on the following tick.
[Frame phase implementation](../src/avm2/frame_phases.cpp) ·
[Reference traces](SWF9_COMPLETION.md#timeline-benchmark-and-external-corpus)

## Mouse and keyboard

- Host pointer dispatch picks the frontmost eligible target in native painter
  order. Painted vector paths, the native button hit state, editable text
  bounds and clipping masks participate. A noninteractive Shape contributes
  its geometry to the enclosing interactive object. Empty space targets Stage.
- `MouseEvent` provides primary down, up, move, over, out, wheel and click.
  `mouseEnabled` and `mouseChildren` control target selection. A click
  requires the press and release to match. `localX` and `localY` are relative
  to the original target. `stageX`, `stageY` and display `mouseX`, `mouseY`
  use host coordinates mapped into Stage pixels. Wheel deltas are signed
  integers in host-normalized lines. The event also carries the held button,
  modifiers and the old or new hover target where applicable.
- `KeyboardEvent.KEY_DOWN` and `KEY_UP` go to the attached `Stage.focus`
  object, or to Stage when focus is empty. Press events use the host's last
  virtual key. Releases use the transition of the held-key snapshot.
  `charCode` is the host's ASCII character and `keyLocation` defaults to
  standard for native input. Modifier state comes from the same snapshot.
- Both event classes have Player 9 constructor fields and support
  `updateAfterEvent()` during host delivery. They use the existing
  capture, target and bubble phases. The owner thread runs AS3 listeners
  through the same entry points that SDL and embedded hosts use.

Writing `Stage.focus` delivers `FocusEvent.FOCUS_OUT` and `FOCUS_IN`
with the old and new endpoints. The active Stage can itself receive focus
and keyboard events. Reassigning the already focused Stage has no extra
effect. Tab can transfer that focus to an eligible document descendant.
An offstage `InteractiveObject` can be selected explicitly. It is returned
by `Stage.focus` and becomes eligible for host key events when attached.
Removing the selected subtree from the stage clears focus, including when
the subtree is reinserted before the next focus query.
`FocusEvent.toString()` includes the type, propagation flags, phase,
related object, Shift state and key code. The independent `focus_events_code`
fixture checks the full trace across Sprite, MovieClip, TextField and
SimpleButton targets and their Stage listeners.
If a `FOCUS_OUT` listener redirects focus, the pending `FOCUS_IN` is
superseded by the nested assignment. The reentrant fixture checks the
resulting event order and Boolean `useHandCursor` preferences.
[Stage focus binding](../src/avm2/stage.cpp) ·
[Reentrant focus fixture](../tests/fixtures/avm2/demo/FocusReentrantMovie.as) ·
[Focus reference](SWF9_COMPLETION.md#reference-sources-rebuilt-as-swf-9)

Tab and Shift+Tab use the native traversal
order and read `tabEnabled`, `tabIndex` and `tabChildren`. `MovieClip.enabled`
defaults to `true`. A clip with `enabled` set to `false` is skipped during
Tab traversal and can still receive scripted mouse events. A
`FocusEvent.KEY_FOCUS_CHANGE` listener can cancel the transition. A nested
focus change takes precedence over the pending Tab. When traversal returns
the currently focused object, `KEY_FOCUS_CHANGE` still reports the proposed
selection. `FOCUS_OUT` and `FOCUS_IN` follow an actual change of focus.
[Same-target Tab fixture](../tests/fixtures/avm2/demo/FocusSameTabMovie.as) ·
[Reference trace](https://github.com/ruffle-rs/ruffle/tree/a10a49fed1b75ad1bac00fc56726f44746950eb1/tests/tests/swfs/avm2/focus_events_key_same_object)

A mouse press selects
focus from the nearest eligible object on the hit path. Pressing empty
space clears focus. Before `mouseDown`, the previous focus object or Stage
receives a cancellable `FocusEvent.MOUSE_FOCUS_CHANGE` with the proposed
`relatedObject`. Calling `preventDefault()` keeps the current focus. Setting
`Stage.focus` in the listener takes precedence.

`Stage.tabChildren` defaults to `true`. Assigning `false` excludes every
Stage descendant from Tab traversal. The document retains its own
`tabChildren` value. Stage itself reads `false`
for `tabEnabled` and `-1` for `tabIndex`. Assigning either raises
`Error` #2071. The SWF 9 fixture disables traversal through Stage,
checks that Tab leaves focus empty and re-enables it from a keyboard event.
[Stage properties](../src/avm2/stage.cpp) ·
[Tab fixture](../tests/fixtures/avm2/demo/TabMovie.as) ·
[Player 9 API reference](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display/Stage.html#tabChildren)

`Sprite.hitArea` accepts a Sprite from the same VM or null. Pointer picking
uses the area's transformed geometry, including its descendant shapes and
when it is hidden. Events target the receiving sprite and report its local
coordinates. A null value restores the receiving sprite's own painted area.
[Target selection](../src/avm2/input_target.cpp) · [Source checks](../tests/fixtures/avm2/demo/HitAreaMovie.as)

`MouseEvent.ROLL_OVER` and `ROLL_OUT` report entry and exit for each object
whose subtree the pointer crosses. Each event targets one object and does
not bubble. Exit events start with the old leaf. Entry events finish with
the new leaf. Shared ancestors keep their hover state between siblings.
`relatedObject` points to the opposite hit target when one exists.
[Focus fixture](../tests/fixtures/avm2/demo/FocusMovie.as)
[Roll fixture](../tests/fixtures/avm2/demo/RollMovie.as)

Set `InteractiveObject.doubleClickEnabled` to true to receive
`MouseEvent.DOUBLE_CLICK`. The default is false. Both presses and both
releases must hit the same object. The first release produces `click`.
When the next release completes the pair, it produces `doubleClick`
after `mouseUp`. The event bubbles with the released button state.
FlashVM uses a 500 ms interval between releases on the VM owner.
Platform timing settings, word selection on double-click, physical key
locations and IME remain open.
[Double-click fixture](../tests/fixtures/avm2/demo/DoubleClickMovie.as) · [Pairing](../src/avm2/input_click.cpp)

[Tab navigation](../src/avm2/tab_navigation.cpp)
[Focus and text guide](AVM2_TEXT_REFLECTION.md)
[Host input](../src/avm2/input_events.cpp) · [Hit selection](../src/avm2/input_target.cpp) · [Event fields](../src/avm2/input_event_fields.cpp) · [Desktop root import](SWF_ROOT_EX.md)

## Authored assets

The AVM2 profile admits native import of JPEG/lossless bitmaps, DefineText,
DefineEditText, embedded fonts and morph shapes. The same decoder restrictions
apply as in AVM1. `DisplayObject.mask` uses the native reciprocal mask link
for rendering and pointer tests. Authored `SymbolClass` bindings still cover
`DefineSprite`.
Scripts can create and edit `BitmapData` and use it in `Bitmap` and
`Graphics.beginBitmapFill`. Scripts can create `TextField` and style it
with `TextFormat`. The SWF 9 timeline plays authored PCM and ScreenVideo.
AS3 media classes and `SymbolClass` bindings for authored bitmaps remain open.
[Media tags](AVM2_SWF9_TAGS.md)
[Bitmap API](AVM2_BITMAP_TIMER.md#bitmapdata-and-bitmap) ·
[Tag admission](../src/swf/avm2_profile.cpp) · [Bitmap fill regression](../tests/avm2_authored_bitmap.cpp)

[Build the test movies](../tests/fixtures/avm2/README.md#scenes-and-events)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:118](../include/flashvm/stage.h#L118) |
| `fvm_stage_set_quality` | function | [include/flashvm/stage.h:67](../include/flashvm/stage.h#L67) |
<!-- source-links:end -->
