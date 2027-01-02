# CAD.sweepSections

[Русский](CAD_CADSWEEPSECTIONS.ru.md) · [CAD module](CAD_MODULE.md) · [CAD.sweep](CAD_CADSWEEP.md) · [CAD.loft](CAD_CADLOFT.md)

Build a BRep shell or solid along one continuous spine through one to sixteen wire sections.

```actionscript
import flashvm.Extensions;
var CAD:Object = Extensions.CAD;
var path:String = CAD.wire("0 0 0 0 0 5", 0);
var a:String = CAD.wire("-1 -1 0 1 -1 0 1 1 0 -1 1 0", 1);
var b:String = CAD.wire("-2 -2 5 2 -2 5 2 2 5 -2 2 5", 1);
var shape:String = CAD.sweepSections(path, 1, 0, 0, 0, a, b);
```

Arguments: `(path, solid, frame, contact, orthogonal, [frame parameters,] section1, ...)`.

- `path`: continuous wire; `solid`: 1 for a closed solid, 0 for a shell. All sections must be closed wires for a solid.
- `frame` chooses the local orientation:
  - 0: corrected Frenet frame (no extra direction arguments).
  - 1: Frenet frame (no direction).
  - 2: discrete frame (no direction).
  - 3: fixed binormal; insert its three XYZ components before the first section.
  - 4: parallel sections; insert six components, the frame normal XYZ and its X-axis XYZ, before the first section. The two directions must not be parallel.
  - 5: auxiliary guide. Insert `guide, lengthRatio, guideContact` before the first section. `guide` is a second wire, distinct from the spine. `lengthRatio=1` pairs points at the same relative arc length; 0 intersects the guide with the plane normal to the spine tangent. `guideContact=0` sets the orientation from the two paths; 1 asks OCCT to keep the guide in contact with the swept surface. These flags are numeric, strictly 0/1. Contact mode may require surface approximation. A guide that becomes the boundary with an automatically varying width is not yet exposed.
  - 6: support face. Insert `support` before the first section. Every spine edge must be a nondegenerate shared topological edge of this face (not merely geometrically coincident). The local frame follows its surface normal. Create a path from a face with [CAD.edgePath](CAD_CADEDGEPATH.md). No projection or automatic selection among multiple faces is performed.
- `contact`: 1 to translate each section to contact the spine; `orthogonal`: 1 to rotate each section perpendicular to the local path tangent. Both flags otherwise 0.
- Place the sections at their desired positions in space; the kernel computes their corresponding locations on the spine. This is not a request for the entire centerline to be replaced by a section-to-section loft.

Returns a new opaque handle in the current independent CAD context. Inputs remain available and unmodified. Invalid arguments return INVALID_ARGUMENT; unsatisfied geometric constraints, self-intersection or other kernel rejection return ERROR; capacity/allocations can return OUT_OF_MEMORY. A solid is published only after closing, orientation and common BRep validation. Explicit vertex placement, guide-as-boundary width variation, arbitrary projected spines on a surface, multi-face support, and multi-wire sections with holes are not provided by this operation. For a single face with holes along a path, use CAD.sweep.

Example: the straight spine and two square sections above produce a tapered solid of volume 140/3 in model units cubed.

## Guide and support examples

For the `path` and `a` defined above, a parallel guide can orient the sweep:

```actionscript
var guide:String = CAD.wire("1 0 0 1 0 5", 0);
var body:String = CAD.sweepSections(path, 1, 5, 0, 0, guide, 1, 0, a);
var boundary:String = CAD.wire("0 0 0 0 0 5 0 3 5 0 3 0", 1);
var support:String = CAD.face(boundary);
var edge:String = CAD.edgePath(support, 1);
var alongFace:String = CAD.sweepSections(edge, 1, 6, 0, 0, support, a);
```

Both bodies have volume 20. The contact flag on the guide is distinct from
section placement on the main spine. The Linux native module regression checks
both guide correspondences, contact with a circular section, a tapered
multi-section guide, a planar support and a torus along the circular edge of a cylindrical face (volume 1.5*pi*pi). OCCT uses BRep surfaces; this is not
an exact analytic contact solver for every profile. For example, an initial
straight-guide contact run using a square section reported volume 19.86538445
instead of 20; the circular-section test checks volume within 0.001.

[Implementation](../../external/occt/extension/cad_sweeps.cpp) · [Regression](../tests/native_module/cad_guided_sweeps.inc).
