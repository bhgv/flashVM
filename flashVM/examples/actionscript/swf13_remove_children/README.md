# Removing a range of display children

[Русский](README.ru.md) · [Method reference](../../../doc/AVM2_REMOVE_CHILDREN.md)

The [document class](RemoveChildrenMovie.as) creates four children, removes
the middle two, then clears the remaining tail via a bound Function. It checks
finite-range errors on a nonempty or empty container and Loader's protected
child list. In a separate phase it inserts a survivor in a REMOVED listener,
moves a selected child to another container, and proves that the original
snapshot removes the moved child from that container without removing the
new survivor. `observe` records direct removal order.

## Build and run

From a native CMake test build directory:

```sh
cmake --build . --target flashvm_tests_avm2_remove_children
ctest -V -R '^flashvm_tests_avm2_remove_children$'
```

The native AS3 compiler generates optimized and unoptimized movies in temporary
directories. The harness checks each movie at SWF12 and SWF13 and
exercises all seven API selections, the two engine modes, and explicit GC.
Only AUTO/FP11.0 with SWF13 should produce the [full expected trace](RemoveChildrenMovie.trace.txt);
other combinations should report `hidden`. A supported JIT must report native
entries with zero fallback. The generated films are never committed.

API: Sprite, DisplayObject, DisplayObjectContainer.removeChildren, addChild,
addChildAt, getChildAt, numChildren, parent, Event.REMOVED, RangeError and Error.
See the [API page](../../../doc/AVM2_REMOVE_CHILDREN.md) for precise
index, event and ownership semantics.
