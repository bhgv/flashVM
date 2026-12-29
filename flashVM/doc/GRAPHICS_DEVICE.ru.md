# Графическое устройство: первый слой C ABI (R12)

[Эталонные пробы backbuffer CPU](GRAPHICS_MULTISAMPLE.ru.md).

[Нативные программы AGAL1 (R14/R15)](GRAPHICS_PROGRAM.ru.md).

[Хранилище текстур RGBA8](GRAPHICS_TEXTURE.ru.md). Счётчик buffers включает записи staging.

[English](GRAPHICS_DEVICE.md) · [Учебный пример](../examples/embedding/graphics_device/README.ru.md)

## Задача и архитектура

Единому движку требуется независимый от оконной системы контракт
графических ресурсов. Этот слой не заменяет 2D-композитор, Scene3D
или OpenCL-провайдер вычислений. Он создаёт отдельное нативное устройство
и общий реестр буферов; в будущем привязка Context3D будет владеть
устройством и передавать в него команды интерпретатора и JIT через C ABI.

```text
        будущий Context3D / AS3 / JIT
                       |
           общий графический C ABI
    лимиты, токены, потеря/восстановление
                 /          \
          CPU reference     native backend
                              (пока mock)
```

В этой первой серии есть CPU-провайдер в памяти и независимая таблица
callback нативного провайдера. Устройство копирует таблицу и принимает
владение состоянием только после успеха создания. Все операции идут
из одного потока владельца; провайдер не входит повторно в устройство
или VM. Токен буфера содержит идентичность устройства и монотонный
номер без повторов до удаления устройства. Нельзя использовать даже
копию токена после удаления самого устройства. Нативные GL-объекты
не выдаются хосту/AVM2.

Логический бюджет учитывает две поверхности RGBA8 и размеры буферов,
а не RSS, метаданные или временный пик выделения при замене. Доступны
очистка back, публикация во front, плотный readback сверху вниз с прямой
альфой, синхронное копирование буферов, finish, потеря контекста и
восстановление пустого контекста. После потери старые токены не оживают.
Callback configure и upload должны быть транзакционными; это договор
доверенного провайдера, не изоляция от ошибочного нативного кода.

## Пакетная подача

[submit](FVM_GRAPHICS_DEVICE_SUBMIT.ru.md) принимает неизменяемые записи
CLEAR/UPLOAD/PRESENT/FINISH. Вся проверка предшествует исполнению;
при отказе провайдера сохраняется точный успешный префикс. Нативные
callback и общий C API одиночных операций переиспользуются.

## Состояние pipeline

Второе, независимое ABI расширение [create_with_pipeline](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.ru.md)
добавляет нативную таблицу принятия состояния. Старые провайдеры ABI v1
сохраняют прежние функции и возвращают UNSUPPORTED при запросе pipeline.
[init](FVM_GRAPHICS_PIPELINE_INIT.ru.md) создаёт обычные нативные умолчания;
[set](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md) проверяет все поля и передаёт
каноническую копию в callback. [get](FVM_GRAPHICS_DEVICE_GET_PIPELINE.ru.md)
наблюдает только последний принятый снимок. Настройка поверхности или потеря
контекста аннулирует его. CPU хранит скаляры, но отклоняет depth, поскольку
attachment отсутствует. Никакая отрисовка не заявлена; clear/present
сохраняют прежнее поведение всей поверхности.

## Типизированные буферы геометрии R14

[Создание](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) задаёт неизменяемую
разметку: вершина содержит 1–64 компоненты IEEE binary32 (4 байта на
компоненту), индекс — один uint16 (2 байта). Общий реестр устройства
сохраняет размеры, число элементов и формат, не изменяя ABI провайдера.
[Загрузка элементов](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) проверяет
точный объём и диапазон перед обычной байтовой операцией; поток владельца
передаёт плотный little-endian payload. [Info](FVM_GRAPHICS_BUFFER_INFO.ru.md)
выдаёт копию разметки, в том числе прежнего RAW-буфера. Тестируется точное
копирование, откат при отказе, бюджет, чужие и истёкшие токены.
[Пример C90](../examples/embedding/graphics_buffers/README.ru.md).
Гостевые VertexBuffer3D, IndexBuffer3D и рисование пока не подключены.

## Что пока не реализовано

Начальная [CPU-привязка Stage3D](AVM2_STAGE3D.ru.md) использует это устройство для реальных clear/present/readback.
Шейдеры, реальные GPU, форматы вершин/текстур,
отрисовка по pipeline, асинхронная подача и связь с DisVM ещё не
подключены. Макет провайдера доказывает общий контракт и откат ошибок,
а не графическое ускорение. Синхронизация пока owner-only; нет render
thread или очереди гостевых команд. Не считать R12 завершённым.

## Справочник

- [fvm_graphics_device_config_init](FVM_GRAPHICS_DEVICE_CONFIG_INIT.ru.md) — Задать пределы устройства до создания.
- [fvm_graphics_device_create](FVM_GRAPHICS_DEVICE_CREATE.ru.md) — Создать графическое устройство потока владельца с нативным провайдером.
- [fvm_graphics_device_create_cpu](FVM_GRAPHICS_DEVICE_CREATE_CPU.ru.md) — Создать детерминированное эталонное устройство в памяти.
- [fvm_graphics_device_destroy](FVM_GRAPHICS_DEVICE_DESTROY.ru.md) — Удалить буферы, поверхности, контекст провайдера и владение.
- [fvm_graphics_device_info](FVM_GRAPHICS_DEVICE_INFO.ru.md) — Наблюдать опубликованное скалярное состояние без callback.
- [fvm_graphics_device_configure](FVM_GRAPHICS_DEVICE_CONFIGURE.ru.md) — Атомарно заменить back- и front-изображения.
- [fvm_graphics_device_clear](FVM_GRAPHICS_DEVICE_CLEAR.ru.md) — Очистить только back-изображение.
- [fvm_graphics_device_present](FVM_GRAPHICS_DEVICE_PRESENT.ru.md) — Опубликовать back-изображение для readback.
- [fvm_graphics_device_readback](FVM_GRAPHICS_DEVICE_READBACK.ru.md) — Скопировать показанную front-поверхность в память хоста.
- [fvm_graphics_buffer_create_typed](FVM_GRAPHICS_BUFFER_CREATE_TYPED.ru.md) — Создать типизированный буфер.
- [fvm_graphics_buffer_info](FVM_GRAPHICS_BUFFER_INFO.ru.md) — Получить разметку.
- [fvm_graphics_buffer_upload_elements](FVM_GRAPHICS_BUFFER_UPLOAD_ELEMENTS.ru.md) — Загрузить диапазон элементов.
- [fvm_graphics_buffer_create](FVM_GRAPHICS_BUFFER_CREATE.ru.md) — Создать нулевой нативный буфер с непереиспользуемым токеном.
- [fvm_graphics_buffer_upload](FVM_GRAPHICS_BUFFER_UPLOAD.ru.md) — Скопировать проверенный диапазон байт в существующий буфер.
- [fvm_graphics_buffer_dispose](FVM_GRAPHICS_BUFFER_DISPOSE.ru.md) — Однократно освободить свой буфер.
- [fvm_graphics_device_finish](FVM_GRAPHICS_DEVICE_FINISH.ru.md) — Синхронизировать работу нативного провайдера.
- [fvm_graphics_device_lose](FVM_GRAPHICS_DEVICE_LOSE.ru.md) — Явно потерять контекст и аннулировать все ресурсы.
- [fvm_graphics_device_restore](FVM_GRAPHICS_DEVICE_RESTORE.ru.md) — Восстановить пустой графический контекст.
- [fvm_graphics_device_submit](FVM_GRAPHICS_DEVICE_SUBMIT.ru.md) — Проверить и исполнить пакет команд.
- [fvm_graphics_pipeline_init](FVM_GRAPHICS_PIPELINE_INIT.ru.md) — Инициализировать общий нативный снимок pipeline.
- [fvm_graphics_device_create_with_pipeline](FVM_GRAPHICS_DEVICE_CREATE_WITH_PIPELINE.ru.md) — Создать устройство с отдельным ABI провайдера pipeline.
- [fvm_graphics_device_set_pipeline](FVM_GRAPHICS_DEVICE_SET_PIPELINE.ru.md) — Проверить и опубликовать копируемое состояние pipeline.
- [fvm_graphics_device_get_pipeline](FVM_GRAPHICS_DEVICE_GET_PIPELINE.ru.md) — Скопировать последний принятый снимок pipeline.
[Чтение геометрии и атрибуты](GRAPHICS_VERTEX.ru.md) · [fvm_graphics_program_run_bound_vertex](FVM_GRAPHICS_PROGRAM_RUN_BOUND_VERTEX.ru.md).

[Индексированное эталонное рисование](GRAPHICS_DRAW.ru.md).

[Состояния конвейера AS3](AVM2_CONTEXT3D_PIPELINE.ru.md). · [fvm_graphics_device_set_blend_factors](FVM_GRAPHICS_DEVICE_SET_BLEND_FACTORS.ru.md).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_buffer_create` | function | [include/flashvm/graphics_device.h:176](../include/flashvm/graphics_device.h#L176) |
| `fvm_graphics_buffer_create_typed` | function | [include/flashvm/graphics_buffer.h:56](../include/flashvm/graphics_buffer.h#L56) |
| `fvm_graphics_buffer_dispose` | function | [include/flashvm/graphics_device.h:187](../include/flashvm/graphics_device.h#L187) |
| `fvm_graphics_buffer_info` | function | [include/flashvm/graphics_buffer.h:83](../include/flashvm/graphics_buffer.h#L83) |
| `fvm_graphics_buffer_upload` | function | [include/flashvm/graphics_device.h:181](../include/flashvm/graphics_device.h#L181) |
| `fvm_graphics_buffer_upload_elements` | function | [include/flashvm/graphics_buffer.h:97](../include/flashvm/graphics_buffer.h#L97) |
| `fvm_graphics_device_clear` | function | [include/flashvm/graphics_device.h:161](../include/flashvm/graphics_device.h#L161) |
| `fvm_graphics_device_config_init` | function | [include/flashvm/graphics_device.h:115](../include/flashvm/graphics_device.h#L115) |
| `fvm_graphics_device_configure` | function | [include/flashvm/graphics_device.h:155](../include/flashvm/graphics_device.h#L155) |
| `fvm_graphics_device_create` | function | [include/flashvm/graphics_device.h:124](../include/flashvm/graphics_device.h#L124) |
| `fvm_graphics_device_create_cpu` | function | [include/flashvm/graphics_device.h:130](../include/flashvm/graphics_device.h#L130) |
| `fvm_graphics_device_create_with_pipeline` | function | [include/flashvm/graphics_device.h:380](../include/flashvm/graphics_device.h#L380) |
| `fvm_graphics_device_destroy` | function | [include/flashvm/graphics_device.h:136](../include/flashvm/graphics_device.h#L136) |
| `fvm_graphics_device_finish` | function | [include/flashvm/graphics_device.h:192](../include/flashvm/graphics_device.h#L192) |
| `fvm_graphics_device_get_pipeline` | function | [include/flashvm/graphics_device.h:397](../include/flashvm/graphics_device.h#L397) |
| `fvm_graphics_device_info` | function | [include/flashvm/graphics_device.h:141](../include/flashvm/graphics_device.h#L141) |
| `fvm_graphics_device_lose` | function | [include/flashvm/graphics_device.h:197](../include/flashvm/graphics_device.h#L197) |
| `fvm_graphics_device_present` | function | [include/flashvm/graphics_device.h:166](../include/flashvm/graphics_device.h#L166) |
| `fvm_graphics_device_readback` | function | [include/flashvm/graphics_device.h:171](../include/flashvm/graphics_device.h#L171) |
| `fvm_graphics_device_restore` | function | [include/flashvm/graphics_device.h:202](../include/flashvm/graphics_device.h#L202) |
| `fvm_graphics_device_set_blend_factors` | function | [include/flashvm/graphics_device.h:412](../include/flashvm/graphics_device.h#L412) |
| `fvm_graphics_device_set_pipeline` | function | [include/flashvm/graphics_device.h:389](../include/flashvm/graphics_device.h#L389) |
| `fvm_graphics_device_submit` | function | [include/flashvm/graphics_device.h:258](../include/flashvm/graphics_device.h#L258) |
| `fvm_graphics_pipeline_init` | function | [include/flashvm/graphics_device.h:372](../include/flashvm/graphics_device.h#L372) |
| `fvm_graphics_program_run_bound_vertex` | function | [include/flashvm/graphics_vertex.h:120](../include/flashvm/graphics_vertex.h#L120) |
<!-- source-links:end -->
