# disvm-input-device

[Русский](disvm-input-device.ru.md) · [Tutorial](../EVDEV.md)

## Syntax

```text
disvm-input-device FD WIDTH HEIGHT /dev/input/eventN [DEVICE ...]
```

Linux hosted media build; DVM_MEDIA_EVDEV=ON (Linux default).
No options or implicit devices. Requires a connection delegated by the launcher.

| Argument | Meaning |
|---|---|
| FD | Owned, already-connected ordered reliable stream descriptor, decimal 3..INT_MAX |
| WIDTH, HEIGHT | Stage size, decimal 1..8388608 pixels each |
| DEVICE | One to four distinct paths, exact /dev/input/event followed by 1–10 digits |

Publishes ordinary read-only input/inputctl files, exact contact count zero.
Data opens check evdev identity/capability and privileges. See
[normalization and failure](../EVDEV.md#normalization-and-failure).
The service waits for transport requests; it does not enumerate, grab or
substitute devices. Close/cancel through the existing Styx lifecycle.

| Exit status | Meaning |
|---|---|
| 0 | Server was established and its service loop ended; not proof of device access |
| 1 | Publication/server setup refused |
| 2 | Invalid argument count/syntax/geometry |

Example: `disvm-input-device "$SERVER_FD" 800 600 /dev/input/event4`.
Requires the selected device and inherited connected descriptor; do not
substitute an arbitrary shell file descriptor.

[Runnable mounted test](../tests/mounted.py) · [Implementation](../input_device.c) ·
[Configuration validation](dvm_evdev_config_valid.md)
