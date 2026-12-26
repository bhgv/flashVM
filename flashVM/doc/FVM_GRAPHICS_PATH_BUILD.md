# fvm_graphics_path_build

[Русский](FVM_GRAPHICS_PATH_BUILD.ru.md) · [Retained clip API](FVM_GRAPHICS_CLIP_DRAW_PATH.md) · [C89 tutorial](../examples/embedding/graphics_path/README.md)

## Purpose

Decode the SWF 10 Graphics command stream into a new owned, editable native path without a VM or raster backend. Cubic commands require SWF 13 or later. Coordinates are local pixels, not twips.

```c
#include <flashvm/graphics_path.h>

FVM_Result fvm_graphics_path_build(
    const long *commands, size_t command_count,
    const double *coordinates, size_t coordinate_count,
    double pen_x, double pen_y, unsigned int swf_version,
    FVM_Path **out);
```

[Declaration](../include/flashvm/graphics_path.h#L37) · [Implementation](../src/capi/graphics_path.cpp#L65) · [Numeric regression](../tests/avm2_graphics_path.cpp)

## Parameters

| Parameter | Meaning |
|---|---|
| commands, command_count | Borrowed contiguous command selectors; maximum 65,535. Null only when count is zero. |
| coordinates, coordinate_count | Borrowed array of doubles; exact number consumed; maximum 393,210. Null only when count is zero. |
| pen_x, pen_y | Initial local pen position, used if the first effective command is not MOVE_TO. |
| swf_version | Container version; at least 10. |
| out | Non-null address of an output path slot. |

Selectors from [graphics_path.h](../include/flashvm/graphics_path.h):

| Selector | Value | Data consumed |
|---|---:|---|
| NO_OP | 0 | none |
| MOVE_TO | 1 | x, y |
| LINE_TO | 2 | x, y |
| CURVE_TO | 3 | control x, y; anchor x, y |
| WIDE_MOVE_TO | 4 | ignored pair; x, y |
| WIDE_LINE_TO | 5 | ignored pair; x, y |
| CUBIC_CURVE_TO | 6 | two control pairs; anchor pair (SWF 13+) |

Used coordinates and the initial pen must be finite and within ±1,000,000. Ignored pairs need not be finite. An initial implicit MOVE is inserted when required; an empty stream yields an empty path. Fill winding is not stored in the path itself.

## Result and ownership

- `FVM_OK`: out receives a new independently owned path; destroy it with `fvm_path_destroy`. No previous value in out is destroyed.
- `FVM_INVALID_ARGUMENT`: invalid selector, count mismatch, null argument or invalid used coordinate.
- `FVM_UNSUPPORTED`: SWF below 10, or cubic selector below 13.
- `FVM_OUT_OF_MEMORY`: allocation failure.

On any failure the output slot and input arrays remain unchanged. Caller owns the buffers throughout the synchronous call. The exact-length requirement and bounded coordinates are FlashVM validation policies; broader historical Flash Player malformed-stream behavior is not certified.
