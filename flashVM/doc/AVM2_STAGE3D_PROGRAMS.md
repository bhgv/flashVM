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
replacement or re-creation. A forgotten program is released by GC.
A bounded native plan allocation consumes the device's resource slot and
byte budget; work is charged before native creation or upload.

Only the direct AGAL1 subset documented in the native API is admitted;
no sampler, indirect addressing or later AGAL. Context3D.setProgram,
constant/attribute binding, drawTriangles, ATF and rendering remain open.
The native C evaluator and GLSL generation can already be used by a host.
