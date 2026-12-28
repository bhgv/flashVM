# Подсказка использования буферов Stage3D (FP12 / SWF23)

[English](AVM2_CONTEXT3D_BUFFER_USAGE.md) · [Буферы геометрии](AVM2_STAGE3D_BUFFERS.ru.md) ·
[Stage3D](AVM2_STAGE3D.ru.md) · [R24](SWF24_SUBSET.ru.md)

FlashVM 0.2776 реализует подсказку использования буфера из Player 12.
Она определяет ожидаемую частоту обновления, а не гарантирует GPU,
производительность или неизменяемость содержимого.

## API ActionScript

- `Context3D.createVertexBuffer(numVertices:int, data32PerVertex:int, bufferUsage:String = "staticDraw"):VertexBuffer3D`.
- `Context3D.createIndexBuffer(numIndices:int, bufferUsage:String = "staticDraw"):IndexBuffer3D`.
- `flash.display3D.Context3DBufferUsage.STATIC_DRAW:String = "staticDraw"` — подсказка для редких записей.
- `flash.display3D.Context3DBufferUsage.DYNAMIC_DRAW:String = "dynamicDraw"` — подсказка для частых записей.

Две неперечисляемые константы только для чтения и необязательные аргументы
требуют FP12/SWF23 или новее **в исполняемом фильме**. Старые или ограниченные
фильмы сохраняют арность прежних фабрик (2 и 1), в том числе на чужих
объектах и связанных фабричных функциях. Минимальная арность не меняется.
Статические ссылки на класс сверх профиля отвергаются при загрузке,
рефлективный поиск и доступ к заимствованным константам тоже ограничены.
Порог класса общий для компилятора Coco/R и каталога IDE; это не гарантия
компиляции всех вызовов Stage3D.

## Параметры и ошибки

Число элементов, компоненты, проверка диапазонов, лимиты нативной памяти
и владение соответствуют [контракту геометрии](AVM2_STAGE3D_BUFFERS.ru.md).
Диспетчер удерживает все аргументы. Сначала числа приводятся к int, затем
необязательная подсказка к String, лишь потом разрешается живое устройство:
это исключает заимствование lease во время повторного входа преобразования.
Неизвестные строки или null вызывают ArgumentError 2008 до создания.
Лишние аргументы старого профиля и неверная арность вызывают 1063.
Запись константы вызывает 1074; запись недоступного имени отклоняется.
При отказе прежние буферы и счётчики ресурсов не меняются.
У скрытых чтений ещё возможен статус отсутствия/неподдержки VM,
а не точное историческое исключение.

При отсутствии аргумента выбирается staticDraw. Оба значения допускают
повторные, включая частичные, загрузки Vector и ByteArray, с одинаковыми
правилами времени жизни, GC, бюджета байтов и работы. Неизменяемая
подсказка хранится в общей записи нативного токена и погашается вместе
с буфером или поколением контекста. Прежние ABI-v1 провайдеры по-прежнему
получают callback выделения байтов. CPU не меняет физическую стратегию
хранения; дополнительный callback аппаратного провайдера остаётся задачей.

## Пример

```actionscript
import flash.display3D.Context3DBufferUsage;
import flash.display3D.VertexBuffer3D;
import flash.display3D.IndexBuffer3D;

var vertices:VertexBuffer3D =
    ctx.createVertexBuffer(3, 2, Context3DBufferUsage.DYNAMIC_DRAW);
var indices:IndexBuffer3D =
    ctx.createIndexBuffer(3, Context3DBufferUsage.STATIC_DRAW);
vertices.uploadFromVector(new <Number>[0,0,1,0,0,1], 0, 3);
indices.uploadFromVector(new <uint>[0,1,2], 0, 3);
vertices.uploadFromVector(new <Number>[0.5,0], 0, 1);
vertices.dispose();
indices.dispose();
```

Требуется живой Context3D и FP12+. Буферы содержат настоящую геометрию;
пример не вызывает draw и не предполагает аппаратной оптимизации.

## Проверка

[Гостевой ABC-тест](../tests/avm2_stage3d_buffer_usage.cpp) проверяет
48 комбинаций SWF22–24, четырёх потолков API, двух порядков корней,
интерпретатора и нативного JIT. Проверяются символьный и рефлективный
допуск, reflection, запрет записи, явная и умолчательная подсказки, отказ
старому связанному вызову, реальные загрузки binary32/uint16, повторная
запись, traced GC, dispose.
[Нативная проверка](../tests/graphics_buffer_typed_fixture.inc) проверяет
общую метаинформацию, отказ провайдера, чужие/погашенные/RAW токены,
бюджет памяти и изоляцию callback.
[Тест компилятора](../../disVM/compiler/test_as3_target.c) проверяет отказ
SWF22 в позиции импорта.

[Фабрики и загрузки](../src/avm2/stage3d_buffers.cpp) ·
[Арность](../src/avm2/stage3d_buffer_members.cpp) ·
[Константы](../src/avm2/stage3d_profiles.cpp) ·
[Нативное создание](FVM_GRAPHICS_BUFFER_CREATE_TYPED_USAGE.ru.md) ·
[Нативный запрос](FVM_GRAPHICS_BUFFER_USAGE.ru.md).

Исторические справочники:
[Context3DBufferUsage](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DBufferUsage.html) ·
[Context3D](https://docs.ruffle.rs/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3D.html).
