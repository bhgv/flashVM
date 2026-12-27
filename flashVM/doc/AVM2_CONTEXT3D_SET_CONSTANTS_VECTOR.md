# Context3D.setProgramConstantsFromVector

[Русский](AVM2_CONTEXT3D_SET_CONSTANTS_VECTOR.ru.md) · [Programs](AVM2_STAGE3D_PROGRAMS.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md)

## Syntax

```actionscript
function setProgramConstantsFromVector(programType:String, firstRegister:int, data:Vector.<Number>, numRegisters:int = -1):void
```

Package: `flash.display3D`. FP11.0 / SWF13 profile.

Copy complete float4 constant registers from the beginning of `data` into
the selected context bank. `programType` is vertex or fragment; the FP11.0
baseline defines 128 vc and 28 fc registers. `firstRegister` is zero-based.
With an explicit nonnegative `numRegisters`, copy that many registers,
ignoring additional vector entries. The default -1 takes the whole vector;
this implementation rejects a partial last register instead of guessing its
missing values. Historical partial-vector behavior still needs comparison.
Count zero is allowed at or before the end of the bank. Every copied Number
must be representable as a finite binary32 value; nonfinite/overflow inputs
raise ArgumentError 2004. Unknown program type raises ArgumentError 2008,
wrong source type raises TypeError 1034 (null gives 2007), invalid register
range, count or insufficient source raises RangeError. A retired context
raises Error. No partial write on rejection. No selection, configured surface
or shader compilation is required. The source vector remains unchanged and
can be discarded or mutated after the operation. Only the owner thread
uses this API; no provider/GPU dispatch occurs.

[C API](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.md) · [Implementation](../src/avm2/stage3d_constants.cpp).
