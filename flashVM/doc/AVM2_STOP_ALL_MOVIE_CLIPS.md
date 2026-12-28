# DisplayObjectContainer.stopAllMovieClips (FP11.8 / SWF21)

[Русский](AVM2_STOP_ALL_MOVIE_CLIPS.ru.md) · [API index](API_INDEX.md) · [R24](SWF13_3D_ROADMAP.md)

## Purpose

This method stops timeline advancement within a selected display subtree,
including the receiver when it is a MovieClip. It neither unloads the scene
nor pauses all FlashVM activity. Unlike [removeChildren](AVM2_REMOVE_CHILDREN.md),
it preserves parent edges, painter ordering and frame selection. This is useful
when a FlashVM view is temporarily inactive but must retain its objects.

## Syntax and availability

```actionscript
public function stopAllMovieClips():void
```

No arguments or return value. Available on DisplayObjectContainer descendants
in SWF21 or newer with an effective FP11.8 or newer API profile; not on Shape,
Bitmap or other noncontainers. Root/child movie versions and API ceilings
remain independent. Native methods are non-enumerable; admitted membership,
hasOwnProperty and bound-method length are tested. Older or capped callers
cannot call the method, including a bound method obtained in a newer movie.
The existing missing-member path for unsupported native/dynamic receivers
can return an unsupported VM status rather than Adobe's precise guest error.

The [documented AIR API](https://airsdk.dev/reference/actionscript/3.0/flash/display/DisplayObjectContainer.html#stopAllMovieClips())
lists the method in AIR 3.8, requires sandbox-aware recursive stopping and
excludes streaming media controlled through NetStream.

## Execution

- Each accessible MovieClip (including the receiver) receives native STOP.
  Containers such as Sprite, Loader and Stage are traversed without stopping
  their own non-MovieClip state. Noncontainer leaves are not traversed.
- Inaccessible sandbox subtrees are skipped without a SecurityError. The
  established movie-origin and allowDomain/allowInsecureDomain policy is reused;
  no security grant is manufactured. A host-delivered bound callback without an
  active guest uses its defining movie, not unrestricted host privileges.
- Parent edges, selected frame, frame script tables and listeners are untouched;
  playback can resume with MovieClip.play(). The operation is not a pause for
  timers, workers, streaming media, or the host event loop.
- The owner thread traverses an explicit worklist under the collector barrier.
  The existing instruction/work budget charges each visited node and child
  edge before stopping any timeline. Exhaustion during traversal publishes no
  stop operations. Allocation or native STOP failure propagates; no separate
  transaction for a failure during native stop publication is promised.
- Extra arguments are rejected with ArgumentError 1063. Retired Stage and
  incompatible receiver are not admitted. No new public C ABI or independent
  traversal-size limit; ordinary configured memory/instruction budgets apply.

## Example

```actionscript
// Stop a particular view without detaching it.
panel.stopAllMovieClips();
// Later choose which nested clips to resume.
panel.animation.play();
```

[Original executable regression](../tests/avm2_stop_all_movie_clips.cpp) authors
three-frame SWF20/21/24 films with real ABC closures and two root arrangements.
It checks both engines with AUTO, FP11.7, FP11.8 and FP13 ceilings (32 cases),
bound callback lifetime across GC, old callers and host delivery, a real Loader,
Sprite, Stage, skipped foreign subtree and explicit grant, sibling/detached
isolation, unchanged frame/parent state and shared work exhaustion.

See also [timeline controls](AVM2_TIMELINE_PATHS.md),
[SWF21–24](SWF24_SUBSET.md) and [implementation](../src/avm2/timeline.cpp).
Historical external Player acceptance and full display/security catalogue
remain open.
