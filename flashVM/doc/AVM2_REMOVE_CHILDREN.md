# DisplayObjectContainer.removeChildren (FP11.0 / SWF 13)

[Русский](AVM2_REMOVE_CHILDREN.ru.md) · [Runnable tutorial](../examples/actionscript/swf13_remove_children/README.md) · [R11 roadmap](SWF13_3D_ROADMAP.md)

Remove a contiguous group of direct display children in painter order. This
operation is useful for replacing a panel's contents or disposing an application
view without repeatedly resolving a shifting index.

## Syntax

```actionscript
public function removeChildren(beginIndex:int = 0, endIndex:int = 0x7fffffff):void
```

The receiver is a `flash.display.DisplayObjectContainer`, for example a Sprite
or MovieClip. Both indices are zero-based, inclusive, and converted to signed
32-bit integers. Omit the arguments to remove all current direct children;
omit the second to remove the tail starting at the first index. A finite end
must be in range and no smaller than the beginning. An empty or out-of-range
start with the special maximum end is a no-op; finite invalid ranges raise
RangeError 2006 without removing any child. Loader owns its internal child list
and rejects this mutation with Error 2069. There is no return value.

## Events, ownership and GC

The original selected identities are captured and rooted before any removal
event; newly inserted children are not included. Removals use the existing
[scene removal primitives](../src/standard/movieclip_scene.hpp) and
[display event dispatcher](../src/avm2/display_events.cpp), with synchronous
REMOVED and, as applicable, REMOVED_FROM_STAGE events. A selected child already
detached by an earlier listener is skipped; a selected child moved to another
parent is removed from its current parent. Earlier successful removals remain
if a later callback raises an error. Call on the VM's owning thread; do not
retain pointers to detached children without an ordinary managed reference.
Unconstructed authored child placeholders follow the existing removeChildAt
visibility boundary.

The [range implementation](../src/avm2/display_list.cpp#L167) and
[versioned member dispatch](../src/avm2/display_method_table.cpp#L63)
are shared by interpreter and native JIT. The method is visible only in
the FP11.0 profile in SWF13; an older container or explicitly older profile
must not reveal it through property lookup. This is not a new public C ABI
and does not change file or host policy. The reference corpus checks the
historical range and reentrancy rules; broader authored timelines, mixed
Loader domains and physical platform results remain separate work.

## Example

```actionscript
var pane:Sprite = new Sprite();
pane.addChild(new Sprite());
pane.addChild(new Sprite());
pane.removeChildren(1); // The first child remains.
pane.removeChildren();  // Empty the pane.
```

See the tutorial for expected event traces, errors, profile and engine checks.

See also: [stopAllMovieClips](AVM2_STOP_ALL_MOVIE_CLIPS.md).
