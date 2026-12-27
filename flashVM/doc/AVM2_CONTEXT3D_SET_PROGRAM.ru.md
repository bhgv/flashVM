# Context3D.setProgram

[English](AVM2_CONTEXT3D_SET_PROGRAM.md) · [Программы](AVM2_STAGE3D_PROGRAMS.ru.md) · [Пример](../examples/actionscript/swf13_stage3d/README.ru.md)

## Синтаксис

```actionscript
function setProgram(program:Program3D):void
```

Пакет: `flash.display3D`. Профиль FP11.0 / SWF13.

Выбирает успешно загруженную Program3D своего живого контекста.
Нативная операция владельца проверяет запись владения и токен до выбора.
При отказе прежняя программа остаётся активной. Контекст удерживает сильную
GC-ссылку на выбранную обёртку, поэтому исчезновение обычных ссылок не
удаляет программу. Смена выбора снимает эту связь. Явный dispose выбранной
программы снимает её; удаление контекста также снимает связь. В автономном
FlashVM null (или undefined, приведённый к null) явно снимает привязку;
точное историческое поведение Adobe для null ещё нужно сопоставить.
Неверный тип — TypeError 1034; пустая, удалённая или чужая программа —
ArgumentError 2004. Удалённый контекст выдаёт Error. Пиксели не рисуются;
эталонный CPU-вычислитель C может выполнить выбранную программу. Интерпретатор
и JIT используют одну нативную операцию.

[C API](FVM_GRAPHICS_PROGRAM_BIND.ru.md) · [Context3DProgramType](AVM2_CONTEXT3D_PROGRAM_TYPE.ru.md) · [Реализация](../src/avm2/stage3d_programs.cpp).
