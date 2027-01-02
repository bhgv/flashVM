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

Arguments: `(path, solid, frame, contact, orthogonal, [frame directions,] section1, ...)`.

- `path`: continuous wire; `solid`: 1 for a closed solid, 0 for a shell. All sections must be closed wires for a solid.
- `frame` chooses the local orientation:
  - 0: corrected Frenet frame (no extra direction arguments).
  - 1: Frenet frame (no direction).
  - 2: discrete frame (no direction).
  - 3: fixed binormal; insert its three XYZ components before the first section.
  - 4: parallel sections; insert six components, the frame normal XYZ and its X-axis XYZ, before the first section. The two directions must not be parallel.
- `contact`: 1 to translate each section to contact the spine; `orthogonal`: 1 to rotate each section perpendicular to the local path tangent. Both flags otherwise 0.
- Place the sections at their desired positions in space; the kernel computes their corresponding locations on the spine. This is not a request for the entire centerline to be replaced by a section-to-section loft.

Returns a new opaque handle in the current independent CAD context. Inputs remain available and unmodified. Invalid arguments return INVALID_ARGUMENT; unsatisfied geometric constraints, self-intersection or other kernel rejection return ERROR; capacity/allocations can return OUT_OF_MEMORY. A solid is published only after closing, orientation and common BRep validation. Explicit vertex placement, auxiliary guide wires, support-surface frames, and multi-wire sections with holes are not provided by this operation. For a single face with holes along a path, use CAD.sweep.

Example: the straight spine and two square sections above produce a tapered solid of volume 140/3 in model units cubed.
