# SWF 9 scenes, Stage and AS3 events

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
Stage. The host supplies `stageWidth`, `stageHeight` and `frameRate`.
AS3 can set `scaleMode`, `align` and `showDefaultContextMenu`.
`getChildAt`, `getChildByName`, `getChildIndex` and `contains` can see
the document child. The host owns the Stage child list. [Stage binding](../src/avm2/stage.cpp)

| API | Behaviour |
| --- | --- |
| `new Event(type:String, bubbles:Boolean = false, cancelable:Boolean = false)` | Create an event with a public name. A new event has null `target` and `currentTarget`. |
| `new EventDispatcher()` | Create an independent dispatcher. The listener table is allocated on first registration. Display objects, Stage and LoaderInfo use the same table. |
| `addEventListener`, `removeEventListener` | Capture and regular subscriptions have distinct identities. The dispatcher retains strong callbacks until removal or collection. Higher priorities run first, then registration order. Weak references remain open. |
| `hasEventListener(type)`, `willTrigger(type)` | Query the recipient, or query the recipient and its ancestors. |
| `dispatchEvent(event)` | Capture runs from Stage to the parent, then the target, then bubble in reverse when enabled. The path is retained across scene edits by listeners. Redispatch uses a fresh instance. Return `false` when the default is prevented. |
| `stopPropagation()`, `stopImmediatePropagation()` | Stop dispatch to further objects. The second method also skips the remaining listeners at the current object. |
| `preventDefault()`, `isDefaultPrevented()` | Mark and read cancellation. `preventDefault` applies to cancelable events. |

Native `ENTER_FRAME` and `LoaderInfo` events deliver at the target.
Stage receives `ENTER_FRAME` after the context movie advances and `RESIZE`
when the host viewport changes in `noScale`.
Dispatch uses the owner's existing GC and execution budget. Automatic
lifecycle events and mouse and keyboard delivery remain open.
[Dispatch and phases](../src/avm2/events.cpp) · [Listener table](../src/avm2/loader_events.cpp)

## Authored assets

The AVM2 profile admits native import of JPEG/lossless bitmaps, DefineText,
DefineEditText, embedded fonts and morph shapes. The same decoder restrictions
apply as in AVM1. Authored `SymbolClass` bindings still cover `DefineSprite`.
Script-side `BitmapData`, `TextField` and media playback remain open.
[Tag admission](../src/swf/avm2_profile.cpp) · [Bitmap fill regression](../tests/avm2_authored_bitmap.cpp)

[Build the test movies](../tests/fixtures/avm2/README.md#scenes-and-events)
