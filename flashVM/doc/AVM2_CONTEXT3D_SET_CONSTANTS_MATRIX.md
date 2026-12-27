# Context3D.setProgramConstantsFromMatrix

[Русский](AVM2_CONTEXT3D_SET_CONSTANTS_MATRIX.ru.md) · [Programs](AVM2_STAGE3D_PROGRAMS.md) · [Tutorial](../examples/actionscript/swf13_stage3d/README.md)

## Syntax

```actionscript
function setProgramConstantsFromMatrix(programType:String, firstRegister:int, matrix:Matrix3D, transposedMatrix:Boolean = false):void
```

Package: `flash.display3D`. FP11.0 / SWF13 profile.

Copy sixteen Matrix3D coefficients into four consecutive registers.
`programType` selects vc or fc, `firstRegister` is zero-based, and
`matrix` must be a live local Matrix3D. False (default) copies its rawData
column-major sequence; true swaps row and column indices before copying.
The source is never altered. All four float4 registers must fit in the
128-register vertex or 28-register fragment bank. The native C API validates
all components before committing the write. Invalid program type gives
ArgumentError 2008, nonfinite components give ArgumentError 2004, wrong
matrix type gives TypeError 1034 (null gives 2007), out-of-range register
span gives RangeError. A retired context gives Error. The call has the
same owner-thread and GC requirements as the vector upload. No surface,
active program or GPU is necessary. A non-symmetric matrix in the SWF test
checks both orders against the native bank; separate Adobe comparison
is still required.

[C API](FVM_GRAPHICS_PROGRAM_SET_CONSTANTS.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.md) · [Implementation](../src/avm2/stage3d_constants.cpp).
