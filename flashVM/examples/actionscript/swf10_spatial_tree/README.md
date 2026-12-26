# Tutorial: spatial pose in a MovieClip tree

[Русский](README.ru.md) · [SpatialTreeTutorial.as](SpatialTreeTutorial.as) · [Guide](../../../doc/SCENE3D_CLIP.md)

This runnable AS3 document class shows how to create a parent and child,
assign a spatial pose, query coordinates relative to the document and return
to 2D. The lesson is numeric; it needs no GPU or perspective rasterization.

## Walkthrough

1. Create a MovieClip group and child; attach both. Child offset is (5,7).
2. Create Matrix3D, translate (50,20,100) and assign transform.matrix3D.
   Attach the exact object and synchronize the original affine XY path.
3. Modify the supplied Matrix3D: the clip now has (80,20,100). Check ===.
   clone() is independent: its identity() does not change the clip.
   Use a clone for a second clip, otherwise attachment throws #2189.
4. Write group.x=90 and group.z=110, checking the same live pose.
   getRelativeMatrix3D(this) maps the child into document coordinates (95,27,110).
   Check null before reading the result.
5. Assign an ordinary Matrix to clear the pose. Set group.z=0 to
   promote (10,20,0) to spatial form again; assign null to matrix3D to reset
   the local affine to identity. Detach child and group. GC frees unreachable
   values; no manual free is needed. Editing the detached pose no longer moves the clip.

## Build and run

From the repository root: CMake, Ninja, C/C++ toolchains, Java, Python 3 and Git.
ASC and compile-time declarations come from the pinned Ruffle revision; they
are not loaded as VM classes.

```sh
cmake -S flashVM -B build-r04 -G Ninja \
  -DFVM_DEFS_FILE="$PWD/flashVM/cmake/profiles/player-images.defs" \
  -DFVM_ENABLE_STYXRPC=OFF -DFVM_BUILD_EXAMPLES=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-r04 --target flashvm_tests_avm2_timeline
git init ruffle-asc
git -C ruffle-asc remote add origin https://github.com/ruffle-rs/ruffle.git
git -C ruffle-asc sparse-checkout set tools/asc core/src/avm2/globals
git -C ruffle-asc fetch --depth 1 --filter=blob:none origin 02ba23c03a2c777d05ccc74af0cd5d733a23aebd
git -C ruffle-asc checkout --detach FETCH_HEAD
python3 flashVM/tests/fixtures/avm2/swf10/run_asc_trace.py --ruffle ruffle-asc \
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_spatial_tree/SpatialTreeTutorial.as
```

Both engines and both ASC optimization settings compare the exact trace.

## Expected trace

```text
group Vector3D(80, 20, 100)
same true
clone 80 0
scalar Vector3D(90, 20, 110) true
item 95 27 110
flat true 10 20
promoted Vector3D(10, 20, 0)
reset true 0 0
```

## API and implementation

| API | Purpose, ownership and limits |
|---|---|
| [MovieClip()](../../../src/avm2/construct_value.inc) | Creates a managed native node. |
| [addChild](../../../src/avm2/display_list.cpp) | Adds a retained parent edge. |
| [removeChild](../../../src/avm2/display_list.cpp) | Detaches a child without manually deleting it. |
| [DisplayObject.x, y, z](../../../doc/AVM2_DISPLAYOBJECT_Z.md) | Read/write local pixels; z=0 creates a spatial pose. |
| [Matrix3D()](../../../doc/AVM2_MATRIX3D_CONSTRUCTOR.md) | New independent identity matrix. |
| [Matrix3D.clone](../../../doc/AVM2_MATRIX3D_CLONE.md) | Creates an independent matrix. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_MATRIX3D_APPENDTRANSLATION.md) | Mutate the receiver coordinates. |
| [DisplayObject.transform](../../../src/avm2/display_transform.cpp) | Bound wrapper retaining the node. |
| [Transform.matrix3D](../../../doc/AVM2_TRANSFORM_MATRIX3D.md) | Attach and borrow the same object. |
| [Transform.getRelativeMatrix3D](../../../doc/AVM2_TRANSFORM_GETRELATIVEMATRIX3D.md) | Fresh relative matrix or null; no GPU wait. |
| [Matrix3D.position](../../../src/avm2/matrix3d.cpp) | Independent translation Vector3D. |
| [Vector3D.x, y, z](../../../src/avm2/vector3d.cpp) | Read the numeric copy. |
| [Matrix()](../../../src/avm2/matrix.cpp) | Allocate an affine matrix; managed by GC. |
| [Transform.matrix](../../../doc/AVM2_TRANSFORM_MATRIX.md) | Copy affine and clear the pose; null promotes to 3D. |
| [trace](../../../src/avm2/core_calls.inc) | Send diagnostics to the test host. |

Owner thread only; no manual destruction. [Spatial scales and angles](../swf10_spatial_basis/README.md) are covered by a separate lesson. Projected rendering, bounds and input hit testing remain open.

Since 0.2514 the [camera lesson](../swf10_attached_projection/README.md) demonstrates attached numeric settings, not rasterization.

Since 0.2515 a separate [whole Transform copy tutorial](../swf10_spatial_copy/README.md) demonstrates independent matrix ownership, color and preservation of the destination camera.
