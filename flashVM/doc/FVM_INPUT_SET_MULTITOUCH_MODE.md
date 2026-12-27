# fvm_input_set_multitouch_mode

[Русский](FVM_INPUT_SET_MULTITOUCH_MODE.ru.md) · [Multitouch contract](AVM2_MULTITOUCH.md) · [API index](API_INDEX.md)

## Purpose

Set requested multitouch routing mode. Stores the inputMode request shared with AS3. Initially GESTURE. This is a request to the embedding backend, not a filter on direct injection.

## Synopsis

[flashvm/touch.h](../include/flashvm/touch.h) · [Implementation](../src/capi/mouse_listeners.cpp)

```c
#include "flashvm/touch.h"

FVM_Result fvm_input_set_multitouch_mode(FVM_Context *context, FVM_MultitouchMode mode);
```

## Parameters

- context — live VM context borrowed for this call. Call only on its owning thread.
- mode — one of [FVM_MULTITOUCH_MODE_NONE](../include/flashvm/touch.h#L57), [FVM_MULTITOUCH_MODE_GESTURE](../include/flashvm/touch.h#L58), [FVM_MULTITOUCH_MODE_TOUCH_POINT](../include/flashvm/touch.h#L59). Other values fail.

## Result and side effects

[FVM_OK](../include/flashvm/flashvm.h#L44) on success; [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) for null, invalid argument or a context undergoing GC/teardown. Failure preserves state. The call does not block or execute guest code. No ownership transfer.

Changes only the context request. The backend decides how to map hardware events. No implicit callback, recognizer reset or permission change.

The C89 ABI is available independently of the selected profile; AS3 names are admitted only for FP10.1/SWF10.

## Example

```c
FVM_Result status = fvm_input_set_multitouch_mode(context, FVM_MULTITOUCH_MODE_TOUCH_POINT);
```

Check status before using the result. Full example including context creation and cleanup: [C90](../examples/embedding/touch_input/README.md).

## See also

- [fvm_input_set_max_touch_points](FVM_INPUT_SET_MAX_TOUCH_POINTS.md)
- [fvm_input_get_max_touch_points](FVM_INPUT_GET_MAX_TOUCH_POINTS.md)
- [fvm_input_get_multitouch_mode](FVM_INPUT_GET_MULTITOUCH_MODE.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:377](../src/core/runtime.hpp#L377) |
| `fvm_input_get_max_touch_points` | function | [include/flashvm/touch.h:69](../include/flashvm/touch.h#L69) |
| `fvm_input_get_multitouch_mode` | function | [include/flashvm/touch.h:78](../include/flashvm/touch.h#L78) |
| `fvm_input_set_max_touch_points` | function | [include/flashvm/touch.h:68](../include/flashvm/touch.h#L68) |
| `fvm_input_set_multitouch_mode` | function | [include/flashvm/touch.h:77](../include/flashvm/touch.h#L77) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_MULTITOUCH_MODE_GESTURE` | enum constant | [include/flashvm/touch.h:58](../include/flashvm/touch.h#L58) |
| `FVM_MULTITOUCH_MODE_NONE` | enum constant | [include/flashvm/touch.h:57](../include/flashvm/touch.h#L57) |
| `FVM_MULTITOUCH_MODE_TOUCH_POINT` | enum constant | [include/flashvm/touch.h:59](../include/flashvm/touch.h#L59) |
| `FVM_MultitouchMode` | enum | [include/flashvm/touch.h:55](../include/flashvm/touch.h#L55) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
