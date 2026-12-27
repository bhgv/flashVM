# Context3D.createProgram

[Русский](AVM2_CONTEXT3D_CREATE_PROGRAM.ru.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.md) · [C API](FVM_GRAPHICS_PROGRAM_CREATE.md)

```actionscript
public function createProgram():Program3D
```

Create an empty Program3D owned by this live context. No arguments. Returns the managed Program3D, whose native resource is charged immediately. A disposed context throws Error; work/allocation exhaustion fails without publication. Construction using new Program3D is rejected. No shader compilation, surface or draw.

FP11.0/SWF13; owner thread only; synchronous. See the complete Stage3DMovie example.

```actionscript
var program:Program3D = context.createProgram();
```
