# Context3D.maxBackBufferWidth and maxBackBufferHeight

[Русский](AVM2_CONTEXT3D_BUFFER_LIMITS.ru.md) · [Stage3D](AVM2_STAGE3D.md) · [FP15](SWF26_SUBSET.md#zoom) · [Configure](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.md)

Use these read/write `int` properties to bound the number of pixels allocated as the window moves between displays or the browser zoom changes. They belong to the live Context3D. A new generation starts at 4096 on each axis. A caller needs SWF26 or newer and an effective API of FP15 or newer, even if a newer movie supplied the object. Earlier callers cannot see either name through `in` or `hasOwnProperty`. Reading or assigning them raises ReferenceError.

| Axis | Property | Smallest allowed setting |
| --- | --- | --- |
| Horizontal | `maxBackBufferWidth` | 32 before the first successful configuration, then the requested logical width |
| Vertical | `maxBackBufferHeight` | 32 before the first successful configuration, then the requested logical height |

On the owner thread, set both limits before configuring the buffer. Each assignment converts the value to `int`, checks that the context is still live, then checks the inclusive bounds. A retired context raises Error. A value outside the interval raises ArgumentError 2004 and keeps the previous limit. Setting a property leaves the current pixels and texture target intact.

```actionscript
context.maxBackBufferWidth = 80;
context.maxBackBufferHeight = 96;
context.configureBackBuffer(64, 64, 2, true, true, true);
trace(context.backBufferWidth, context.backBufferHeight);
```

At density 1 and zoom 1.375 the logical 64 by 64 square scales to 88 by 88 pixels. The width stops at 80, so the trace prints 80 and 88. Zoom 2 yields 80 by 96. Returning to zoom 1 yields 64 by 64. The logical destination stays the same.

FlashVM applies limits on the next configuration or [display scale change](FVM_STAGE_SET_DISPLAY_SCALE.md). A logical request over either maximum fails. A reduced limit caps scaled growth independently per axis. The default 4096 retains the existing rejection of out-of-range scaled dimensions. FlashVM still supports small positive logical sizes used in its software fixtures. The per-device memory budget and work limits still apply. No property reserves storage or reports physical VRAM.

## Verification

Run `ctest -R avm2_stage3d_zoom --output-on-failure` from the build directory. Each of the 30 version tests has its own 30-second budget. The [runner](../tests/avm2_stage3d_zoom.cpp) also accepts the environment variable `FVM_TEST_STAGE3D_SWF` for one Player version from 17 through 43 or one AIR root from 44, 50 and 51. With the variable unset it runs all 684 cases. [Guest code](../tests/avm2_stage3d_zoom_abc.inc) checks both engines with AUTO, FP14, FP15, FP20, FP21 and FP22. It pairs each Player version with SWF16 in both orders. AIR is the application root with a SWF16 child.

[SDK reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#maxBackBufferWidth) · [Player API additions](PLAYERGLOBAL_FP13_20.csv) · [Accessors](../src/avm2/stage3d_members.cpp) · [Configuration](../src/avm2/stage3d_calls.cpp) · [Scaling](../src/capi/stage3d_c.cpp)
