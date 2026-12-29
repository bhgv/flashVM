# Context3D.setRenderToTexture

**0.2831 · SWF25 Standard** — [colorOutputIndex · MRT](#mrt).

**0.2829 · SWF25 Standard** — [RGBA_HALF_FLOAT](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md#half) в слотах fs0–15 и в качестве цели 2D или куба. Ниже описан базовый профиль.

[English](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.md) · [Stage3D](AVM2_STAGE3D.ru.md) · [Нативная область](GRAPHICS_RENDER_TARGET.ru.md) · [Туториал AS3](../examples/actionscript/swf13_stage3d_draw/README.ru.md)

## Синтаксис

```actionscript
context.setRenderToTexture(texture:TextureBase,
    enableDepthAndStencil:Boolean = false,
    antiAlias:int = 0, surfaceSelector:int = 0):void
```

Базовый FP11.0 / SWF13. Синхронно в потоке владельца текущего настроенного Context3D. Передаётся живая RGBA8 Texture или CubeTexture именно этого контекста; владение не передаётся. Выбирается mip 0. surfaceSelector — 0 для 2D, 0..5 для cube (+X, −X, +Y, −Y, +Z, −Z). antiAlias допускает 0 (одна проба), 2, 4 или 8 на встроенном CPU. Multisampling выделяет временные RGBA8-пробы (четыре байта на пробу); успешный draw делает resolve в текстуру. Если depth/stencil включён, независимая временная D24S8 (четыре байта на пробу) создаётся с depth 1 и stencil 0 в рамках бюджета устройства. Флаг оптимизации createTexture/createCubeTexture принимается как подсказка без изменения CPU-хранилища. Блокирующего I/O нет.

При успехе область удерживает сильную управляемую ссылку, устанавливает полный viewport, выключает scissor и направляет обычные clear, draw и изменения pipeline в цель. Для непустого draw раннего профиля требуется успешная очистка с ненулевой эффективной маской; нулевой draw только проверяет цель и геометрию. Цвет сохраняется в выбранной текстуре. Front, размеры back и номер вывода не меняются. Записывается только выбранная грань, остальные mip и грани сохраняются. Чтение объекта цели тем же шейдером отклоняется.

Неверная грань, удалённая/чужая текстура или antiAlias вне 0/2/4/8 вызывают ArgumentError; неверный тип — TypeError. Нет живого Context3D — Error. Отказы памяти и бюджета исполнения передаются вызывающему. Ошибка сохраняет прежнюю цель. Dispose выбранной текстуры, успешные configureBackBuffer, present или dispose контекста завершают область. Present по-прежнему выводит только backbuffer. Возврат в back освобождает временные пробы цвета и D24S8 и восстанавливает сохранённый pipeline back. Геометрия, программы, константы и слоты выборки общие.

## Пример

```actionscript
var result:Texture = context.createTexture(2, 2, Context3DTextureFormat.BGRA, true);
context.setRenderToTexture(result, true);
context.clear(0, 0, 0, 1);
context.drawTriangles(indices, 0, 1);
context.setRenderToBackBuffer();
context.setTextureAt(0, result);
```

Предполагаются уже привязанные геометрия и программа, не читающая result при записи. Программу выборки привязать только для следующего прохода. Полный [SWF из исходника](../examples/actionscript/swf13_stage3d_draw/Stage3DDrawMovie.as) проверяет ошибки выбора, два прохода и GC.

[Общий C-вход](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md) реализует выбор; [управляемый адаптер](../src/avm2/stage3d_render_target.cpp) выполняет приведение аргументов, GC-связи и учёт бюджета для интерпретатора и JIT. [Возврат в back](AVM2_CONTEXT3D_SET_RENDER_TO_BACK_BUFFER.ru.md). [Договор MSAA](GRAPHICS_MULTISAMPLE.ru.md) · [Пример MSAA](../examples/actionscript/swf13_stage3d_multisample/README.ru.md). Автоматические mip, точное историческое глобальное состояние pipeline и физический GPU остаются открытыми. Совпадение с Adobe не заявлено.

<a id="mrt"></a>
## SWF25 · Standard MRT

В SWF25 при эффективном FP14 доступен необязательный пятый аргумент
`colorOutputIndex:int = 0`. У более раннего API остаются четыре аргумента.
Для индексов 1–3 требуется [Standard на CPU](FVM_STAGE3D_CONFIGURE_STANDARD_REFERENCE.ru.md).
Сначала выберите выход 0. Этот вызов начинает новую область и снимает
прежние дополнительные привязки. Для следующих выходов укажите разные
текстуры с теми же размерами, режимом глубины и числом проб. Разрешены
пропуски, например 0 и 3. Поддержаны mip 0, грани куба 0–5, RGBA8 и
[RGBA16F](AVM2_CONTEXT3D_TEXTURE_FORMAT.ru.md#half). Одна текстура не может
занимать два слота даже при разных гранях. Все цели должны принадлежать
текущему устройству, потоковая загрузка для целей исключена.

После выбора всех целей вызовите clear. Маска цвета применяется ко всем
целям, D24S8 общая. При рисовании шейдер обязан записывать ровно активные
выходы и не читать цели. Для 2/4/8 проб используются отдельные массивы
цвета, оплачиваемые из бюджета устройства. Повторный upload помечает для
обновления только затронутую грань. При ошибке выбора прежняя область
сохраняется. При ошибке рисования сохраняются и разрешённые цвета, и пробы,
и глубина. Удаление любой привязанной цели, успешные configureBackBuffer,
present или setRenderToBackBuffer освобождают всю область.

Пример предполагает настроенный backbuffer, две разные текстуры a и b,
привязанные буферы и программу AGAL2 с выходами oc0 и oc3.

```actionscript
context.setRenderToTexture(a, true, 4, 0, 0);
context.setRenderToTexture(b, true, 4, 0, 3);
context.clear(0, 0, 0, 1);
context.drawTriangles(indices, 0, 1);
context.setRenderToBackBuffer();
```

[Context3D](https://airsdk.dev/reference/actionscript/3.0/flash/display3D/Context3D.html#setRenderToTexture()) ·
[ABC](../tests/avm2_stage3d_standard_mrt.inc) · [CPU](../src/capi/graphics_target_mrt.inc) ·
[AGAL2](GRAPHICS_AGAL2.ru.md#guest-mrt-02831).

[SWF26 / FP15](SWF26_SUBSET.ru.md#preserve) допускает рисование и чтение без первой очистки при подходящем профиле выбора и вызова. Там же приведены условия переноса D24S8.

[FP16 Standard Constrained](SWF27_SUBSET.ru.md#limited) использует общий бюджет Standard с отдельным профилем одного выхода. По ссылке приведены пределы регистров и текстур.
