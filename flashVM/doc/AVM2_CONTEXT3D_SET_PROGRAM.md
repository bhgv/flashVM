# Context3D.setProgram

[Русский](AVM2_CONTEXT3D_SET_PROGRAM.ru.md) · [Programs](AVM2_STAGE3D_PROGRAMS.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md)

## Syntax

```actionscript
function setProgram(program:Program3D):void
```

Package: `flash.display3D`. FP11.0 / SWF13 profile.

Select one successfully uploaded Program3D belonging to the live context.
The owner-thread native operation checks the lease and token before selecting
it. A rejected selection leaves the prior one active. The context retains
a strong GC edge to the selected wrapper, so dropping ordinary references
does not destroy the live program. Switching selection releases that edge.
Explicit dispose of the selected program detaches it; context disposal also
drops the edge. For standalone FlashVM, passing null (or undefined coerced
to null) explicitly unbinds; the exact historical Adobe null behavior
remains to be compared. A wrong type raises TypeError 1034; an empty,
disposed or foreign program raises ArgumentError 2004. A retired context
raises Error. No pixels are drawn; the C CPU reference can evaluate the
selected program. Both interpreter and JIT enter the same native operation.

[C API](FVM_GRAPHICS_PROGRAM_BIND.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.md) · [Implementation](../src/avm2/stage3d_programs.cpp).
