# Stage3D: контекст и граница владельца (FP11.0 / SWF 13)

**0.3060.** [Context3D.maxBackBufferWidth / maxBackBufferHeight](AVM2_CONTEXT3D_BUFFER_LIMITS.ru.md). Пределы по осям действуют с FP15 и принадлежат конкретному контексту.

[Программы AS3 (R14)](AVM2_STAGE3D_PROGRAMS.ru.md).

[English](AVM2_STAGE3D.md) · [ABI графического устройства](GRAPHICS_DEVICE.ru.md) · [Учебный пример AS3](../examples/actionscript/swf13_stage3d/README.ru.md)

[Буферы геометрии AS3](AVM2_STAGE3D_BUFFERS.ru.md)
[Текстуры AS3](AVM2_STAGE3D_TEXTURES.ru.md).

[Ограниченный профиль Stage3D](AVM2_CONTEXT3D_PROFILE.ru.md) (FP11.4; добавлен в 0.2770).
[Согласование профилей Stage3D](AVM2_STAGE3D_PROFILE_MATCHING.ru.md) (0.2775, FP11.8/12).
[Подсказка bufferUsage](AVM2_CONTEXT3D_BUFFER_USAGE.ru.md) (0.2776, FP12).
[RectangleTexture](AVM2_RECTANGLE_TEXTURE.ru.md) (0.2777, FP11.8).

## Архитектура

Stage3D вводит плоскость вывода отдельно от обычного списка отображения.
R13–R18 предоставляют от нуля до четырёх переносимых плоскостей активной
главной Stage. Встраиваемый контекст по умолчанию имеет одну; desktop выбирает четыре. Плоскость и Context3D — управляемые нативные значения.
VM сохраняет их идентичность при GC; Context3D владеет реальным графическим
устройством, а не только строкой драйвера. Интерпретатор и нативный JIT
используют один C API для настройки, очистки, показа и удаления ресурсов.

Имена классов, типизированный вектор и `Event.CONTEXT3D_CREATE` требуют
профиля FP11.0 в SWF 13. Вызывающий относится к тому же источнику Stage,
как и для существующих объектов StageVideo. Новых файловых или сетевых
разрешений не добавляется.

## Поддержанный API

| Имя | Договор |
| --- | --- |
| `Stage.stage3Ds:Vector.<Stage3D>` | Новый фиксированный вектор длиной по настройке хоста, с постоянными объектами для оставшихся индексов. Прямого создания нативной плоскости нет. |
| `Stage3D.context3D:Context3D` | Только чтение; null до создания и после удаления. |
| `Stage3D.x, y:Number` | Изменяемое положение в пикселях Stage, сначала 0. Учитывается при компоновке опубликованного слоя хоста. |
| `Stage3D.visible:Boolean` | Изначально true; хранится независимо от контекста и рендеринга. |
| `Stage3D.requestContext3D(mode:String = "auto"):void` | Запланировать запрос у владельца; auto [проверяет GLES](STAGE3D_GLES.ru.md), software выбирает CPU; неизвестный режим вызывает ArgumentError. Каждый принятый запрос имеет свою границу завершения; очередь каждой плоскости ограничена 1024. На границе вывода — один запрос, плоскости обслуживаются по кругу. |
| `Context3DRenderMode.AUTO, SOFTWARE` | Строковые константы auto и software. |
| `Event.CONTEXT3D_CREATE` | Строка context3DCreate, событие плоскости после создания контекста. |
| `ErrorEvent.ERROR` | Событие плоскости при отказе создания устройства. |
| `Context3D.driverInfo:String` | [Драйвер и счётчики](FVM_STAGE3D_RENDERER_INFO.ru.md). Живой контекст сообщает CPU, гибридный OpenGL ES 3 или диагностический программный GLES. Удалённый сообщает "Disposed". |
| [Context3D.configureBackBuffer](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) · [fvm_stage_set_display_scale](FVM_STAGE_SET_DISPLAY_SCALE.ru.md) | Положительные размеры ≤ 4096 пикселей и в пределах логического бюджета 32 МиБ. [antiAlias](AVM2_CONTEXT3D_CONFIGURE_BACK_BUFFER.ru.md) принимает 0, 2, 4 или 8; true (по умолчанию) выделяет D24S8 на пробу, false — только цвет; другие значения вызывают Error. При отказе прежние поверхности сохраняются. |
| `Context3D.clear(red:Number=0,green:Number=0,blue:Number=0,alpha:Number=1,depth:Number=1,stencil:uint=0,mask:uint=0xffffffff):void` | Заполнить активную цель; компоненты ограничены [0,1] с округлением в RGBA8, NaN в ноль. Биты 0/1/2 mask выбирают цвет/глубину/stencil; отсутствующие attachments не меняются. Нужна настроенная поверхность. |
| `Context3D.present():void` | Копировать back во front, завершить область текстуры и увеличить номер показа. Запросить перерисовку у хоста. |
| `Context3D.dispose(recreate:Boolean=true):void` | Немедленно освободить поверхности и буферы. true планирует новый контекст при следующем выводе, false оставляет null. Dispose отменяет ожидающие запросы. Старые ссылки остаются удалёнными. |

С 0.2770 второй аргумент profile допускается с FP11.4. Смена профиля создаёт новое поколение; запрос того же сохраняет идентичность.

## Владение и последовательность вызовов

1. Подписаться на событие плоскости до запроса контекста. Запрос возвращается
   без выполнения гостевого кода. Владелец VM вызывает
   [fvm_stage_prepare_render](FVM_STAGE_PREPARE_RENDER.ru.md) на следующей
   границе вывода, не из уже исполняемого обработчика ActionScript.
2. Контекст публикуется до события; запрос из обработчика обслуживается
   только на следующей границе. Повторный запрос того же профиля с существующим контекстом
   уведомляет о том же объекте; другой допущенный профиль создаёт новое поколение.
3. Настроить и очистить back-буфер; только present меняет доступное хосту
   front-изображение. Владелец копирует его через
   [fvm_stage3d_info](FVM_STAGE3D_INFO.ru.md) и
   [fvm_stage3d_readback](FVM_STAGE3D_READBACK.ru.md).
4. Dispose удаляет нативное устройство; успешная замена фильма удаляет
   старую плоскость даже при сохранении управляемых ссылок. Сборка мусора
   или удаление контекста также освобождает устройство. Нативный
   дескриптор не передаётся наружу.

## Границы реализации

CPU-бэкенд и предел четырёх плоскостей — явные переносимые решения FlashVM, а не заявление равенства настольным GPU Adobe. Доступно рисование треугольников AGAL с D24S8, проверкой глубины и [stencil](AVM2_CONTEXT3D_STENCIL.ru.md). [Выборка текстур шейдером](GRAPHICS_AGAL_TEXTURE.ru.md) доступна в CPU-эталоне. [Цели AS3](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) поддерживают 2D и cube, временную D24S8 и первую очистку. См. [поддержку драйверов и ограничения](STAGE3D_GLES.ru.md). [Композиция слоя](FVM_STAGE3D_COMPOSITE.ru.md) использует front над StageVideo и под 2D.
Второй аргумент допускается с FP11.4; последующие профили и точное поведение constrained остаются в роадмапе.
Readback хоста — расширение FlashVM, не API Adobe. Логический бюджет
относится к устройству, а не RSS процесса.

[Жизненный цикл](../src/avm2/stage3d_objects.cpp) ·
[Общие вызовы](../src/avm2/stage3d_calls.cpp) ·
[Нативная регрессия](../tests/avm2_stage3d.cpp) ·
[Роадмап R13–R18](SWF13_3D_ROADMAP.ru.md).
[Привязка атрибутов AS3](AVM2_CONTEXT3D_SET_VERTEX_BUFFER.ru.md) · [Context3DVertexBufferFormat](AVM2_CONTEXT3D_VERTEX_FORMAT.ru.md).

[Рисование треугольников цветового режима](AVM2_CONTEXT3D_DRAW_TRIANGLES.ru.md).

[Состояния конвейера AS3](AVM2_CONTEXT3D_PIPELINE.ru.md) · [Глубина](AVM2_CONTEXT3D_DEPTH.ru.md).

[drawToBitmapData](AVM2_CONTEXT3D_DRAW_TO_BITMAP_DATA.ru.md) читает активную поверхность без present.

См. [C API композиции](FVM_STAGE3D_COMPOSITE.ru.md): видимость, положение, отображение Stage → растр и отсечение. До четырёх независимых плоскостей. Проверка физического хоста остаётся открытой.

## Несколько слоёв и хост

[Настройка числа и альфы](FVM_STAGE3D_CONFIGURE.ru.md) до загрузки SWF или между кадрами. Каждый допущенный индекс имеет независимый Context3D и собственный логический бюджет 32 МиБ. При уменьшении числа удалённые контексты теряют нативные ресурсы, запросы отменяются; старые объекты не оживают при увеличении. Оставшиеся индексы не меняют идентичность. Порядок FlashVM — от меньшего индекса к большему; по умолчанию viewport непрозрачен. Для автономного приложения можно включить source-over без изменения ARGB/RGBA в гостевом рендеринге и readback. [AIR SDK Stage3D](https://airsdk.dev/reference/actionscript/3.0/flash/display/Stage3D.html) описывает историческую непрозрачность и отдельный слой над StageVideo; точный порядок индексов и GPU-паритет требуют проверки Adobe.

## Потеря устройства от хоста

[C-вызов потери](FVM_STAGE3D_LOSE.ru.md) сохраняет Stage3D, но немедленно удаляет его Context3D и старые ресурсы, заменяет запросы одним пересозданием на будущей границе вывода. Независимые плоскости продолжают работать. Приложение должно создавать ресурсы снова на context3DCreate. Это проверяемая CPU-политика; доставка событий физических GPU и проверка поведения Adobe остаются открыты.

**0.2778:** [CPU baselineExtended](AVM2_STAGE3D_EXTENDED.ru.md) — явное включение, RGBA8 2D/NPOT до 4096, 13 mip; cube/ATF и GPU не расширены.

**0.2779:** [AGAL wrap U/V](AVM2_STAGE3D_WRAP.ru.md) — SWF24/FP13, независимые оси, 2D; динамический setSamplerStateAt и GPU остаются открыты.

**0.2780:** [Нативное состояние fs](GRAPHICS_PROGRAM_SAMPLER_STATE.ru.md) — bank, ignoresampler, общий preflight и расчёт работы; AS3 допуск ещё открыт.

**0.2781:** [Гостевое состояние fs](AVM2_CONTEXT3D_SET_SAMPLER_STATE.ru.md) — FP11.6/SWF19, три класса, метод и AGAL ignoresampler; оси FP13/SWF24, CPU-подмножество, GPU остаётся открытым.

[FP21 · Context3D.totalGPUMemory](SWF32_SUBSET.ru.md#targets).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_stage3d_info` | function | [include/flashvm/stage3d.h:20](../include/flashvm/stage3d.h#L20) |
| `fvm_stage3d_readback` | function | [include/flashvm/stage3d.h:34](../include/flashvm/stage3d.h#L34) |
| `fvm_stage_prepare_render` | function | [include/flashvm/stage.h:128](../include/flashvm/stage.h#L128) |
| `fvm_stage_set_display_scale` | function | [include/flashvm/stage.h:54](../include/flashvm/stage.h#L54) |
<!-- source-links:end -->
