# Sound.extract (ActionScript 3)

[Русский](AVM2_SOUND_EXTRACT.ru.md) · [Concepts](AVM2_SWF10_SOUND_EXTRACT.md) · [C API](FVM_SOUND_PCM_EXTRACT.md)

## Syntax

    import flash.media.Sound;
    import flash.utils.ByteArray;
    extract(target:ByteArray, length:Number, startPosition:Number = -1):Number

Native instance method available from SWF 10. Reads supported decoded MP3 into target, independent of SoundChannel playback. The method is a fixed, non-enumerable trait with two required arguments.

| Parameter | Meaning |
|---|---|
| target | Managed same-context ByteArray. The destination starts at its current position; endian is respected. Null is rejected. |
| length | Maximum count of 44.1 kHz stereo frames, not bytes or individual channel values. FlashVM accepts finite 0..4294967295, truncating fractional values. |
| startPosition | Explicit frame position in the same units; default -1 resumes from the per-Sound extraction cursor (initially 0). Other supported values are finite 0..4294967295, truncated. |

Returns the number of frames actually written (0 if pending, empty, zero-count or EOF). Each frame contains left and right float32 (8 bytes). The array position advances by 8 × result; a pre-existing suffix is not discarded. Gaps are zero-filled by the existing ByteArray growth policy. Explicit successful seek on a loaded source sets the source cursor, including zero-count or past-EOF calls; subsequent resume reads from that new position. Reload resets the source cursor; playback does not control it. ByteArray.position is entirely separate. No transfer of native/source ownership occurs.

## Failures and host requirements

- Wrong arguments: ArgumentError 1063, TypeError 1034 for failed coercion, TypeError 2007 for null target, RangeError 1506 for invalid numeric range.
- SecurityError 2122 if decoded external source lacks an admitted, matching final location. Absent/pending data return zero. Decoding may succeed without permission to extract.
- Memory or execution-work limits may terminate the operation before writing samples; there is no implicit request to the audio device. Any argument coercion may execute guest code before validation.
- SWF 9 does not expose the trait through late-bound presence or call. Reading and writing its missing name or invoking it cause sealed-member errors.
- Completed external sources are supported; other sources, progressive reads and dynamic Sound generation are tracked separately in [R08](SWF13_3D_ROADMAP.md).

This is synchronous owner-thread work over a loaded source. Use small requests and a listener for asynchronous load; preserve ByteArray for subsequent analysis. See the [complete tutorial](../examples/actionscript/swf10_sound_extract/README.md) and [implementation](../src/avm2/library_sound_extract.cpp).
