# fvm_stage_video_set_sampling

[Русский](FVM_STAGE_VIDEO_SET_SAMPLING.ru.md) · [Native planes](STAGE_VIDEO_PLANES.md) · [Get sampling](FVM_STAGE_VIDEO_GET_SAMPLING.md)

Set the source crop of an existing plane without changing its destination
rectangle, decoded data, media clock or source attachment. Include
`flashvm/stage_video.h` and link FlashVM.

```c
FVM_Result fvm_stage_video_set_sampling(FVM_Context *context, unsigned int index,
    const FVM_StageVideoSampling *sampling);
```

| Parameter | Meaning |
| --- | --- |
| context | Borrowed live VM context, only on its owner thread, outside GC, resource release and destruction. |
| index | Zero-based plane index, strictly below the configured count. |
| sampling | Borrowed nonnull input; all four finite values copied. `pan_x`, `pan_y` are normalized offsets in [-1,1]; `zoom_x`, `zoom_y` are independent magnification factors in [1,8]. Default pan=(0,0), zoom=(1,1). |

For each axis of a source picture, the visible normalized span is
1/zoom and its origin is (1-span) × (pan+1)/2. At unity zoom, pan has no
visible effect. The CPU compositor maps pixel centers inside the same
viewport into this crop, using nearest sampling. Raw copied pictures
and reported source dimensions still describe the entire frame.
Sampling is reset with plane retirement or movie replacement, not
when attaching a new NetStream. The destination structure and info
structure keep their existing ABI.

**Results:** [`FVM_OK`](../include/flashvm/flashvm.h#L44) means accepted; a changed value advances the revision
and requests redraw. An identical value is a no-op. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47)
means invalid context/index, null input, out-of-range value, infinity or NaN;
previous state, revision and pending redraw remain unchanged.
The call performs no allocation, decoder work, I/O, blocking or guest
callback and does not retain the input pointer.

```c
FVM_StageVideoSampling crop = {-1.0, 0.0, 2.0, 1.0};
FVM_Result result = fvm_stage_video_set_sampling(context, 0, &crop);
```

This chooses the left half and full height when plane 0 exists. Check
the result before drawing. The [complete C90 example](../examples/embedding/stage_video/README.md)
checks readback and the empty-plane case. The [pixel test](../tests/stage_video_composite.cpp)
checks both axes, rotation and rollback. See [CPU compositor](FVM_STAGE_VIDEO_COMPOSITE.md)
and [AS3 pan/zoom](AVM2_STAGE_VIDEO.md).

[Header](../include/flashvm/stage_video.h) · [Implementation](../src/capi/stage_video_c.cpp).

StageVideo orientation — [fvm_stage_video_set_rotation](FVM_STAGE_VIDEO_SET_ROTATION.md) · [fvm_stage_video_get_rotation](FVM_STAGE_VIDEO_GET_ROTATION.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:380](../src/core/runtime.hpp#L380) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_stage_video_get_rotation` | function | [include/flashvm/stage_video.h:120](../include/flashvm/stage_video.h#L120) |
| `fvm_stage_video_set_rotation` | function | [include/flashvm/stage_video.h:113](../include/flashvm/stage_video.h#L113) |
| `fvm_stage_video_set_sampling` | function | [include/flashvm/stage_video.h:136](../include/flashvm/stage_video.h#L136) |
| `FVM_StageVideoSampling` | struct | [include/flashvm/stage_video.h:39](../include/flashvm/stage_video.h#L39) |
<!-- source-links:end -->
