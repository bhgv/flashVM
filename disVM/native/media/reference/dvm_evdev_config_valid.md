# dvm_evdev_config_valid

[Русский](dvm_evdev_config_valid.ru.md) · [Linux input tutorial](../EVDEV.md)

## Syntax

```c
#include "input_evdev.h"
int dvm_evdev_config_valid(const DvmEvdevConfig *config);
```

CMake: `disvm_input_evdev`, Linux, C99, DVM_MEDIA_HOSTED and DVM_MEDIA_EVDEV enabled.

## Parameters and result

| Field | Contract |
|---|---|
| config | Read-only borrowed structure; NULL invalid |
| paths | Borrowed NUL-terminated distinct `/dev/input/event` paths followed by 1–10 decimal digits; unused slots ignored |
| count | 1–4 occupied paths |
| width, height | Fixed stage dimensions in pixels, each 1–8388608 inclusive |

Returns nonzero if the shape is admissible, zero otherwise. No allocations,
I/O, enumeration, permission checks or modifications. Independent calls
are safe with immutable arguments. This is syntax validation, not device
availability.

## Example

```c
DvmEvdevConfig cfg = {{"/dev/input/event4", "/dev/input/event5"}, 2, 800, 600};
if (!dvm_evdev_config_valid(&cfg)) return 1;
DvmInputTree *tree = dvm_input_tree_create(&dvm_input_evdev, &cfg, 0);
if (!tree) return 1;
/* Serve a connected transport; destroy server before tree. */
dvm_input_tree_destroy(tree);
```

`dvm_input_evdev` is the borrowed driver table. Keep the structure and its
strings valid and unchanged until the tree is destroyed. Its open callback checks
the actual devices on data-fid admission; receive may wait on the devices,
observing cancellation, and close consumes its owned capture. Use the existing
input tree; no concurrent receive or close from the caller on that capture.

[Tree creation](dvm_input_tree_create.md) · [Command](disvm-input-device.md) ·
[Header](../input_evdev.h) · [Implementation](../input_evdev.c) ·
[Runnable test](../tests/input_evdev.c)
