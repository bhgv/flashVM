# Stage3D Program3D upload and ownership

[Русский](AVM2_STAGE3D_PROGRAMS.ru.md) · [Native AGAL API](GRAPHICS_PROGRAM.md) · [Stage3D tutorial](../examples/actionscript/swf13_stage3d/README.md)

FP11.0 / SWF13 admits Program3D and its factory. The managed object owns
one token from the same graphics-device registry as buffers and textures.
Both execution engines dispatch through the existing Stage3D native library
call path. There is no separate JIT shader decoder.

[Context3D.createProgram](AVM2_CONTEXT3D_CREATE_PROGRAM.md) allocates an
empty program at the current owner boundary. [Program3D.upload](AVM2_PROGRAM3D_UPLOAD.md)
borrows full ByteArray spans at absolute offset zero, not their current
positions. Native C decodes and copies the two plans; guest positions,
endian settings and arrays remain unchanged. After success changing the
arrays does not change the retained plans. Errors leave the earlier pair.
[Program3D.dispose](AVM2_PROGRAM3D_DISPOSE.md) is idempotent.

Managed roots protect receiver and arguments until the call completes.
The native owner lease outlives GC wrappers but not the context device.
Old program tokens cannot reach a new device after disposal, movie
replacement or re-creation. An unselected forgotten program is released by GC.
A bounded native plan allocation consumes the device's resource slot and
byte budget; work is charged before native creation or upload.

Only the direct AGAL1 subset documented in the native API is admitted;
including [basic AGAL1 2D tex](GRAPHICS_TEX_PROGRAM.md). Indirect addressing, later AGAL, ATF, cube/LOD sampling and GPU rendering remain open. Attribute binding and reference drawTriangles are available.
The native C evaluator and GLSL generation can already be used by a host.

## Program selection and context registers

[Context3D.setProgram](AVM2_CONTEXT3D_SET_PROGRAM.md) selects an uploaded token. A strong GC slot preserves the selected wrapper; a weak back edge allows explicit disposal to detach it without retaining the context. GC finalization does not dereference the back edge.

[Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.md) selects the separate vc/fc bank. [Vector](AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.md) and [Matrix](AVM2_CONTEXT3D_SET_CONSTANTS_MATRIX.md) uploads copy complete registers through the same C API without GPU or drawing. ByteArray constant upload belongs to a later API (AIR 3.1) and is not admitted here. [AIR reference](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html).

[Reference color triangle drawing](AVM2_CONTEXT3D_DRAW_TRIANGLES.md).
