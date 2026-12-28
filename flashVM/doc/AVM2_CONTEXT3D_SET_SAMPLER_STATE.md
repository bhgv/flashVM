# Context3D.setSamplerStateAt (FP11.6 / SWF19)

FlashVM v0.2781 exposes the existing [effective native sampler bank](GRAPHICS_PROGRAM_SAMPLER_STATE.md)
to AVM2. All three native class QNames and the method are admitted from
SWF19/FP11.6 by the **calling** ABC plan and selected API ceiling. A borrowed
Context3D, class or function cannot bypass the caller's admission. The
compiler uses the same class-name minimum table.

`setSamplerStateAt(sampler:int, wrap:String, filter:String, mipfilter:String):void`
has exactly four arguments and eight slots (0–7). The three immutable
constant classes in `flash.display3D` expose:

| Class | Constant | Exact string | Minimum |
| --- | --- | --- | --- |
| Context3DWrapMode | CLAMP / REPEAT | clamp / repeat | FP11.6 |
| Context3DWrapMode | CLAMP_U_REPEAT_V / REPEAT_U_CLAMP_V | clamp_u_repeat_v / repeat_u_clamp_v | FP13 / SWF24 |
| Context3DTextureFilter | NEAREST / LINEAR | nearest / linear | FP11.6 |
| Context3DMipFilter | MIPNONE / MIPNEAREST / MIPLINEAR | mipnone / mipnearest / miplinear | FP11.6 |

Arguments are coerced in order before resolving the live device. Invalid
slots, unknown strings and premature mixed wrap reject with ArgumentError
#2004; wrong argument counts reject with #1063. A disposed receiver is
rejected using the existing Context3D error path. Invalid operations do not
modify the bank. A replacement context after loss begins with repeat,
nearest, no mip.

Program3D.upload admits the AGAL1 ignoresampler flag only from FP11.6.
Binding ordinary programs or reuploading a bound pair applies referenced
declared state; ignoresampler preserves effective state. Incompatible
cube/rectangle state is checked before texture reads or drawing.
The same U/V restrictions apply to dynamic state and [AGAL wrapping](AVM2_STAGE3D_WRAP.md).

This is a CPU reference subset, not a physical GPU implementation or full
historical exception/driver equivalence. FP14+ filters and extended
texture encodings remain open.

Verification: [ABC](../tests/avm2_stage3d_sampler_state.cpp) —
80 combinations of SWF18/19/23/24, AUTO and four explicit ceilings,
mixed root order, interpreter and native JIT; reflection, borrowed calls,
upload admission, effective state, malformed calls and context loss.
[Native](../tests/graphics_program_sampler_state.c) verifies colors, LOD,
work and preflight; [catalogue](../tests/avm2_api_profiles.cpp) verifies
540 Stage3D name admissions. [Compiler](../../disVM/compiler/test_as3_target.c)
checks rejected imports and exact targets with/without ZWS.

Historical API reference: [method](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setSamplerStateAt()) ·
[wrap](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DWrapMode.html) ·
[filter](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DTextureFilter.html) ·
[mip](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3DMipFilter.html).
