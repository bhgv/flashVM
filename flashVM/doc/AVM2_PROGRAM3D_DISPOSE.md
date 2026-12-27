# Program3D.dispose

[Русский](AVM2_PROGRAM3D_DISPOSE.ru.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.md) · [C API](FVM_GRAPHICS_PROGRAM_DISPOSE.md)

```actionscript
public function dispose():void
```

No arguments or return value. Invalidates the native program token if still live; subsequent calls are harmless. Release the owner lease without touching a retired device. An upload after dispose fails. GC and context teardown also release resources. No draw or driver call.

FP11.0/SWF13; owner thread only; synchronous. See the complete Stage3DMovie example.

```actionscript
program.dispose();
```
