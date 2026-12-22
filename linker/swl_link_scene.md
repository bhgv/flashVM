# swl_link_scene

[Русский](swl_link_scene.ru.md)

Build a complete SWF from a prepared scene. SWL writes version 8 unless the plan includes a `W` contour, which requires version 10. This entry point serves callers that already chose the exposed artwork, frame actions, and character IDs. SWL packs contours, fills, bitmap records, placement matrices, nested timelines and linkage names.

```c
#include "swl.h"

int swl_link_scene(const void *plan, size_t size, int compressed,
    SwlWriter writer, void *user, char *error, size_t capacity);
```

| Parameter | Meaning |
| --- | --- |
| `plan`, `size` | Readable `SWLP1` bytes and their exact length, up to 32 MiB. No terminating NUL. |
| `compressed` | `0` for FWS. `1` for CWS at the default zlib level. |
| `writer`, `user` | Callback and its context. The callback receives borrowed bytes and returns nonzero after consuming them. Copy bytes to retain them. |
| `error`, `capacity` | Optional writable diagnostic and its byte capacity. Pass `NULL, 0` to omit it. |

The result is `1` after the callback accepts the complete movie, or `0` on invalid input, allocation failure, decoded SWF above 4 MiB, compression failure or callback refusal. SWL invokes the callback once after assembly and opens no filesystem paths. Independent calls have their own buffers. Run the call on a worker if the calling thread must keep responding.

## Plan syntax

The header is `SWLP1 fps frames`. The stage is 1000 × 600 pixels at an integer rate. Whitespace separates tokens. Each timeline has exactly its declared number of `F` records and one final `E`. Resource definitions appear on the root timeline before they are used. Sprite timelines may refer to those definitions.

| Command | Operands |
| --- | --- |
| `S` | ID, fill RGB, fill alpha, second gradient RGB, stroke RGB, stroke alpha, stroke width in pixels, and an `M L Q C Z` path followed by `;`. Use `-1` to disable a color and `0..255` for alpha. Curve control points precede the endpoint. |
| `W` | Same operands as `S`. Use the nonzero fill rule for SVG artwork. Contours with the same winding retain their overlap. Opposing contours cancel where the resulting winding is zero. |
| `B` | Shape ID, bitmap ID, width and height in pixels. |
| `J` | Bitmap ID and previously checked base64 media. |
| `P` | ID, depth, matrix `a b c d x y`, and instance name or `~` for omitted. ID 0 changes the transform at an existing depth. Translation is in pixels. |
| `D` | Depth to remove. |
| `T` | Sprite ID and frame count, followed by its timeline through `E`. |
| `L` | Frame label. |
| `A` | Lowercase hex of compiled AVM1 actions, including ActionEnd. |
| `H` | Button ID, character ID, destination frame, ancestor count. Use `-1` to target the root. |
| `X` | Number of exports and pairs of character ID and linkage name. |
| `F`, `E` | ShowFrame and End. |

Names start with a Latin letter or underscore, followed by up to 63 Latin letters, digits, underscores, dots or hyphens. The assembler validates syntax and size. The caller supplies linked character IDs and checked action blocks and images.

A one-frame scene with a red square at depth 1 uses the plan below. Pass the concatenated lines as `plan` with `size = strlen(plan)`.

```text
SWLP1 24 1
S 1 16711680 255 -1 -1 255 0 M 0 0 L 50 0 L 50 50 L 0 50 Z ;
P 1 1 1 0 0 1 10 10 square
F
E
```

This API is available in SWL builds containing SWLP1 support. The resulting SWF contains standard tags and uses no DisVM-specific framing. Action blocks supplied by the caller determine their own player requirements.

[Header](include/swl.h) · [Implementation](src/scene.c) · [Runnable tests](tests/scene.c) · [IDE authoring](../ide/SCENE-AUTHORING.md)

[Measure contours](swl_scene_bounds.md) · [Link a scene to ABC](swl_link_abc_scene.md)
