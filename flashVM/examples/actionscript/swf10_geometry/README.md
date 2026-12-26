# Tutorial: project a point through SWF 10 geometry

This example is a single document-class AS3 program. It composes a transform, takes it apart, rebuilds it and projects a fractional point. It also checks whether inversion recovers the original point.

## Steps

1. Create an identity Matrix3D and append scale (2,3,1) and translation (10,-5,2). Applying it to (1.25,2.5,3) gives (12.5,2.5,5).
2. Decompose to quaternion orientation and recompose a fresh matrix. The determinant is 6. The component vector is an independent snapshot.
3. Create a standalone camera with focal length 100. Utils3D divides the projected coordinates by depth 5, giving x=250 and y=50.
4. Invert the restored transform. If invert returns false, report the singularity; if true, transform the world point back and round the small binary32 error in its y coordinate.

MovieClip and all geometry values are managed by the VM; no native free, callback or cross-thread access is required. There is no rendered scene, attached camera or GPU demonstration in this example.

[Русский](README.ru.md) · [Source](GeometryTutorial.as) · [Guide](../../../doc/AVM2_SWF10_GEOMETRY.md)

## Build and run

From the repository root, with CMake, Ninja, a C/C++ toolchain, Java, Python 3 and Git. The pinned checkout supplies compiler and compile-time API declarations. The runner wraps generated ABC in SWF 10 and loads it in FlashVM.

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
  --runner build-r04/flashvm_tests_avm2_timeline flashVM/examples/actionscript/swf10_geometry/GeometryTutorial.as
```

The runner compares expected traces in both engines with ASC optimization on and off. Native JIT is verified where available. Temporary compiler files are cleaned up automatically.

## Expected output in each mode

```text
world 12.5 2.5 5
restore true 6
screen 250 50 5
local 1.25 2.5 3
```

## API and implementation

| API | Use in this program |
|---|---|
| [Matrix3D()](../../../doc/AVM2_MATRIX3D_CONSTRUCTOR.md) | Create an independent identity matrix. |
| [Matrix3D.appendScale](../../../doc/AVM2_MATRIX3D_APPENDSCALE.md) | Compose the scale in place. |
| [Matrix3D.appendTranslation](../../../doc/AVM2_MATRIX3D_APPENDTRANSLATION.md) | Compose translation in parent coordinates. |
| [Vector3D()](../../../doc/AVM2_VECTOR3D_CONSTRUCTOR.md) | Create a managed point. |
| [Matrix3D.transformVector](../../../doc/AVM2_MATRIX3D_TRANSFORMVECTOR.md) | Return a fresh transformed point. |
| [Matrix3D.decompose](../../../doc/AVM2_MATRIX3D_DECOMPOSE.md) | Return independent component snapshots. |
| [Matrix3D.recompose](../../../doc/AVM2_MATRIX3D_RECOMPOSE.md) | Rebuild in place; check the Boolean result. |
| [PerspectiveProjection()](../../../doc/AVM2_PERSPECTIVEPROJECTION_CONSTRUCTOR.md) | Create a standalone numeric camera. |
| [PerspectiveProjection.toMatrix3D](../../../doc/AVM2_PERSPECTIVEPROJECTION_TOMATRIX3D.md) | Return an independent projection matrix. |
| [Utils3D.projectVector](../../../doc/AVM2_UTILS3D_PROJECTVECTOR.md) | Return a new projected point with homogeneous depth. |
| [Matrix3D.clone](../../../doc/AVM2_MATRIX3D_CLONE.md) | Copy the matrix without aliasing. |
| [Matrix3D.invert](../../../doc/AVM2_MATRIX3D_INVERT.md) | Invert in place on success only. |
| Vector3D.x, y, z, w | Read numeric coordinates. [Contract](../../../doc/AVM2_SWF10_GEOMETRY.md#vector3d); [source](../../../src/avm2/vector3d.cpp#L190). |
| Matrix3D.determinant | Inspect the determinant without changing the matrix. [Contract](../../../doc/AVM2_SWF10_GEOMETRY.md#matrix3d); [source](../../../src/avm2/matrix3d.cpp#L180). |
| Orientation3D.QUATERNION | Select the quaternion representation. [Contract](../../../doc/AVM2_SWF10_GEOMETRY.md#matrix3d); [source](../../../src/avm2/display_options.cpp#L176). |
| PerspectiveProjection.focalLength | Set the focal distance in pixels. [Contract](../../../doc/AVM2_SWF10_GEOMETRY.md#perspective); [source](../../../src/avm2/perspective.cpp#L272). |
| [Math.round](../../../src/avm2/math_members.cpp) | Round the displayed value. |
| [trace](../../../src/avm2/core_calls.inc) | Send the trace to the host. |

[Complete geometry method reference](../../../doc/AVM2_SWF10_GEOMETRY_REFERENCE.md).

Since 0.2514 see also the [attached camera tutorial](../swf10_attached_projection/README.md).
