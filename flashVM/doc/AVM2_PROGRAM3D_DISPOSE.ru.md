# Program3D.dispose

[English](AVM2_PROGRAM3D_DISPOSE.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.ru.md) · [C API](FVM_GRAPHICS_PROGRAM_DISPOSE.ru.md)

```actionscript
public function dispose():void
```

Нет аргументов и возвращаемого значения. Аннулирует нативный токен, если жив; повторные вызовы безвредны. Снимается ссылка владельца без обращения к удалённому устройству. Upload после dispose отклоняется. GC и удаление контекста также освобождают ресурс. Нет draw и вызова драйвера.

FP11.0/SWF13; только поток владельца; синхронный вызов. См. полный пример Stage3DMovie.

```actionscript
program.dispose();
```
