# Context3D.createProgram

[English](AVM2_CONTEXT3D_CREATE_PROGRAM.md) · [Program3D](AVM2_STAGE3D_PROGRAMS.ru.md) · [C API](FVM_GRAPHICS_PROGRAM_CREATE.ru.md)

```actionscript
public function createProgram():Program3D
```

Создаёт пустую Program3D живого контекста. Аргументов нет. Возвращает управляемую Program3D, нативный ресурс сразу учтён. Удалённый контекст выдаёт Error; исчерпание работы/памяти не публикует объект. new Program3D отклоняется. Нет компиляции шейдера, поверхности и draw.

FP11.0/SWF13; только поток владельца; синхронный вызов. См. полный пример Stage3DMovie.

```actionscript
var program:Program3D = context.createProgram();
```
