# Compose and edit FTE content without laying out a line

[Русский](README.ru.md) · [GroupElement API](../../../doc/AVM2_SWF10_GROUP_ELEMENT.md) · [Source](GroupElementMovie.as) · [Expected trace](GroupElementMovie.trace.txt)

Use this SWF 10 example to learn the ownership and editing of mixed content before rendering. No device font, GUI, external file or FONTS capability is required.

## Build and run

From the repository root use Git, C/C++ toolchain, CMake, Ninja, Python 3 and Java. Skip the first three commands if the pinned ASC checkout is ready. The minimal-jit profile exercises native execution without fonts; for the font-enabled comparison select text-jit.defs and a separate build directory.

```sh
git clone --filter=blob:none --no-checkout https://github.com/ruffle-rs/ruffle.git ruffle-asc
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc checkout 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
cmake -S flashVM -B build-group -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF
cmake --build build-group --parallel 4 --target flashvm_tests_avm2_timeline flashvm_tests_avm2_group_tree
ctest --test-dir build-group --output-on-failure --no-tests=error -R '^flashvm_tests_avm2_group_tree$'
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-group/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 \
  flashVM/examples/actionscript/swf10_group_element/GroupElementMovie.as
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py \
  --runner build-group/flashvm_tests_avm2_timeline --ruffle ruffle-asc --swf-version 10 --ticks 2 \
  flashVM/tests/fixtures/avm2/swf10_group_gc/GroupGCMovie.as
```

## Follow the program

1. The MovieClip document class imports the three concrete content types and the base reference type. The items helper creates a temporary typed vector, inserts a mandatory first value and optional non-null second. It returns the vector under ordinary GC ownership.
2. The constructor creates differently styled text runs and a GraphicElement (even a null graphic has one marker). Passing the vector to GroupElement retains the children but copies the list; setting input.length=0 does not change content. The class/superclass and constructor traces verify the native identity.
3. The start/index traces read the direct child count, raw and visible text, parent identity, block placeholder and raw character lookup. The Object alias tests declared fixed membership, non-enumerability and bound method arity.
4. mergeTextElements joins ab and cd into the original a, leaving b detached with its original text. Set userData to 42, then split at offset 2: the old node stays and the new node gets the suffix and the same locked style, without copying userData.
5. groupElements nests the two text nodes and returns their parent. Lookup on the outer group returns that inner group rather than a leaf. Changing the suffix with replaceText proves live text is not cached. ungroupElements moves the children back, leaving an empty detached group.
6. replaceElements removes the suffix and inserts detached b. The result vector retains the removed node; changing the input vector does not affect the group. Delete the graphic with a null replacement, then reinsert it at the end.
7. Constructor exception blocks reject owned/null children without locking the supplied format and reject a dynamically supplied incompatible vector. The dynamic setElements call also rejects an incompatible vector. Subsequent exception blocks try a currently owned child, duplicate, self-reference and cycle. Each catch traces unchanged content and parent edges. Setting a nested group to rotate90 then trying to rotate a child fails without changing its old rotation. Raw length is not a valid character index. Merging a group with text also fails.
8. setElements(null) detaches direct children without destroying a nested group's contents. Clearing the nested group detaches a; GC owns all objects, so no explicit free is needed.

[GroupGCMovie](../../../tests/fixtures/avm2/swf10_group_gc/GroupGCMovie.as) drops the parent and sibling locals and retains only one child. The runner collects after the first tick. On the second tick the parent, marker and sibling are still reachable; detachment clears the backlinks. [Direct C-entry regression](../../../tests/avm2_group_tree.cpp) additionally verifies counted NUL/surrogates, group edits, unchanged output on invalid calls, forced GC and work exhaustion. The SWF runner uses both ASC compiler variants and checks interpreter and actual JIT counters, with exact trace comparison.

## API guide

Consult the individual method pages in the [GroupElement reference](../../../doc/AVM2_SWF10_GROUP_ELEMENT.md). The common C ABI is internal; no public ABI version changes. groupElement is a managed strong edge, not a borrowed raw pointer; do not retain borrowed C pointers after dropping roots. No TextBlock or TextLine is created. Rendering, line shaping and the historical Player oracle remain separate.

Try calling replaceElements with a currently attached child, then remove it first and reinsert it. The order and identities are deterministic. Restore the authored input when using the exact expected trace.
