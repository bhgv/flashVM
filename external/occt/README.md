# Optional CAD kernel

[Русский](README.ru.md) · [FlashVM CAD API](../../flashVM/doc/CAD_MODULE.md)

Unmodified source subset of [Open CASCADE Technology 7.6.3](https://github.com/Open-Cascade-SAS/OCCT/tree/V7_6_3).
Upstream tar archive SHA-256:
`3f95808e2c5060c5b5001770b5e42c7d9a849b23d925272bc70a5a2377413aa9`.
The `upstream/` subtree contains 5,915 text files (about 49 MB):
`TKernel TKMath TKG2d TKG3d TKGeomBase TKBRep TKGeomAlgo TKTopAlgo TKPrim TKShHealing TKBO TKBool TKFillet TKOffset TKMesh TKFeat`
and their source packages, message header, build metadata and license.
No upstream test suite, examples, documentation tree, Draw, visualization
toolkits, data exchange toolkits, prebuilt library or submodule. Three
non-UTF-8 UnitsAPI preferences (CurrentUnits, MDTVBaseUnits, MDTVCurrentUnits)
are omitted; the CAD adapter uses unitless model coordinates and does not
expose the unit preference service. The CMake overlay `profile/adm/RESOURCES` uses upstream BUILD_PATCH to
install only the three retained resources without modifying upstream. Existing STEPcode stays the exchange layer.

The upstream code is LGPL 2.1 with the OCCT exception, not the FlashVM MIT
license. Retain the [license](upstream/LICENSE_LGPL_21.txt) and
[exception](upstream/OCCT_LGPL_EXCEPTION.txt) when distributing. OCCT is built
as replaceable shared libraries; the CAD module uses only the existing
FlashVM C API table and has no direct linkage to the VM. The adapter is
first-party; its C++11 setting does not change the VM's C++98 core.

From the repository root, using CMake 3.10:

```sh
mkdir build-cad
cd build-cad
cmake ../flashVM -DFVM_BUILD_OCCT_CAD=ON -DCMAKE_BUILD_TYPE=Release
cmake --build . --target fvm_cad -- -j4
```

The optional switch defaults to OFF. The source and private SDK are built
by CMake, not downloaded or searched for in a system CAD installation. The
module and shared dependencies are together under
`bundled/occt/sdk/lib` (Windows: `bundled/occt/sdk/bin`).
Use an absolute module path with the trusted host module loader.
`FVM_OCCT_JOBS` is an optional Makefiles parallelism limit.
Source/build/installation directory overrides are for development; by
default all paths refer to the bundled source and current build tree.
See the CAD API help for operation semantics and limits.
