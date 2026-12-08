# swl_scene_bounds

[Русский](swl_scene_bounds.ru.md)

Measure the control-point bounding box used to register raw artwork. The box encloses endpoints and Bézier controls in pixels and excludes stroke width. Swept curve extrema can lie inside this box.

```c
#include "swl.h"

int swl_scene_bounds(const void *path, size_t size, double box[4]);
```

| Parameter | Meaning |
| --- | --- |
| `path`, `size` | Borrowed byte span for one uppercase `M L Q C Z` contour sequence, followed by `;`. The path starts with `M`. Maximum 32 MiB. |
| `box` | Caller-owned four-element array. On success receives `[minX, minY, maxX, maxY]`. |

Return `1` on success. Invalid inputs return `0` and leave the box untouched. The function uses no file I/O or shared scene state. Separate callers may run concurrently.

```c
const char path[] = "M 3 2 Q 8 10 5 4 Z ;";
double box[4];

if (swl_scene_bounds(path, sizeof(path) - 1, box)) {
    /* box contains {3, 2, 8, 10}. */
}
```

[Link a scene](swl_link_scene.md) · [Header](include/swl.h) · [Implementation](src/scene_shape.c) · [Verification](tests/scene.c)
