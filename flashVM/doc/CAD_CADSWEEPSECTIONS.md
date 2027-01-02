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
  - 5: auxiliary guide. Insert `guide, lengthRatio, guideContact` before the first section. `guide` is a second wire, distinct from the spine. `lengthRatio=1` pairs points at the same relative arc length; 0 intersects the guide with the plane normal to the spine tangent. `guideContact=0` sets the orientation from the two paths; 1 asks OCCT to keep the guide in contact with the swept surface. 2 uses a straight-rail linear width law as described below. `lengthRatio` remains strictly 0/1; `guideContact` accepts 0, 1 or 2. Contact mode 1 may require surface approximation.
  - 6: support face. Insert `support` before the first section. Every spine edge must be a nondegenerate shared topological edge of this face (not merely geometrically coincident). The local frame follows its surface normal. Create a path from a face with [CAD.edgePath](CAD_CADEDGEPATH.md). No projection or automatic selection among multiple faces is performed.
- `contact`: 1 to translate each section to contact the spine; `orthogonal`: 1 to rotate each section perpendicular to the local path tangent. Both flags otherwise 0.
- Place the sections at their desired positions in space; the kernel computes their corresponding locations on the spine. This is not a request for the entire centerline to be replaced by a section-to-section loft.

Returns a new opaque handle in the current independent CAD context. Inputs remain available and unmodified. Invalid arguments return INVALID_ARGUMENT; unsatisfied geometric constraints, self-intersection or other kernel rejection return ERROR; capacity/allocations can return OUT_OF_MEMORY. A solid is published only after closing, orientation and common BRep validation. Explicit vertex placement, guide-as-boundary for general curved or composite rails, arbitrary projected spines on a surface, multi-face support, and multi-wire sections with holes are not provided by this operation. For a single face with holes along a path, use CAD.sweep.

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

### Straight guide as a width boundary (0.3181)

```actionscript
var slopingGuide:String = CAD.wire("1 0 0 2 0 5", 0);
var tapered:String = CAD.sweepSections(path, 1, 5, 0, 0, slopingGuide, 1, 2, a);
```

With `guideContact=2`, both paths must consist of one straight, open,
nondegenerate edge; their oriented start and end points lie in the two
planes perpendicular to the spine. The two radial offsets must be
nonzero and point in the same direction. The only section is already
planar at the start, with the guide's start on its boundary. Both placement
flags must be zero; a solid requires a closed section. The endpoint scale
is the ratio of the two rail offsets, in the range [1e-6, 1e6]; distances
use the kernel's confusion tolerance and directions its angular tolerance.
No hidden reorientation, projection, extra profile or automatic OCCT
contact law is used. Either length-ratio flag has the same result for
these straight rails. The implementation uses a ruled BRep between the
source section and a corresponding homothetic translated copy. For the
square above, volume is 140/3; a radius-one circle gives 35*pi/3. Open
planar wires can produce a shell. Curved/composite rails, crossing or
twisting offsets, profiles without a determined plane, and multiple
sections in this mode are rejected rather than approximated. The guide
is a geometric surface boundary constraint, not necessarily a separate
topological edge in the output.

[Width implementation](../../external/occt/extension/cad_rail_width.cpp).

[Implementation](../../external/occt/extension/cad_sweeps.cpp) · [Regression](../tests/native_module/cad_guided_sweeps.inc).
