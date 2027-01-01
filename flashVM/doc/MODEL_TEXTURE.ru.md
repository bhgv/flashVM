# Прямой вывод модели в текстуру GLES3

**v0.3039.** [Поза скелета](../../ide/tutorials/viewer-3d-rig.ru.md) доступна через общую текстуру и текстуру хоста. [Рендерер](../src/capi/model_texture.cpp) проверяет исходные точки, веса и грани при совпадении локальных номеров ревизий разных VM. При изменении одной позы повторная загрузка VBO не нужна. [Проверка смены владельца](../tests/graphics_gles_model_texture.cpp) имитирует совпадающие номера и разные координаты.

**0.3034.** В обоих [ожиданиях](../ports/gles/egl_shared.cpp) используется значение GLuint64 со всеми установленными битами, как требует GL_TIMEOUT_IGNORED. [Номер сетки](../src/core/stage_planes.hpp) и [счётчик загрузок](../src/capi/gles/preview.cpp) ограничены максимумами своих беззнаковых типов. Строгая сборка C++98 обходится без литералов ULL из заголовков Android и macOS и без необязательных макросов MinGW. [Исчерпание номеров](../tests/avm2_model_preview.cpp) по-прежнему включает побайтовое сравнение.

**0.3032 · Просмотрщик AS3.** Запустите `./8.sh` и откройте модель. При аппаратном EGL ES3 окно может запросить **GPU direct**. Параметр `--renderer gles3-software` допускает также диагностический драйвер (**GLES3 SW direct**). Для сравнения используйте `--renderer cpu`. При выходе строка `FlashVM direct model hardware=1 frames=N` показывает число кадров, реально выведенных аппаратно. Нулевой флаг означает программный драйвер. Обычный счётчик сеток по-прежнему включает миниатюры.

[Просмотрщик](../../ide/as3/Viewer3D.as3) вызывает **BitmapData.presentModel3D(camera, wire)** для прозрачного слоя вывода. Коды 4 и 5 обозначают отложенный запрос на аппаратное или диагностическое рисование. Для чтения пикселей используйте drawModel3D или drawModelWire3D. [Запись корня](../src/render/movie_raster_model.inc) допускает один целый прямоугольник без масштаба и изменения цвета с переносом на целое число пикселей. [Отдельный контекст](../frontend/common/sdl_window_model.inc) рисует его в потоке SDL, сохраняя прежнюю текстуру до показа нового кадра. Рабочий поток рисует команды до прямоугольника и после него в два слоя RGBA. Меню, скелет и другие окна сохраняют порядок. Изменение позы требует полной записи сцены. При скрытии или закрытии просмотрщика возвращается обычный вывод.

[Тест связки](../../ide/tests/check_as3_file_dialog.py) принимает `--direct` с теми же четырьмя путями, что и `--camera-burst`. Он проверяет общий диалог, масштаб и вращение PLY в обоих режимах исполнения, сверяет пиксели и число показанных кадров через SDL offscreen и EGL без экрана.

**0.3031.** [Мост рабочего стола](../src/capi/model_texture_host.h) может подключать привязанную текстуру хоста как цветовую цель. Хост владеет памятью и предоставляет уровень 0 формата RGBA8 с размерами растра. [Рендерер](../src/capi/gles/preview.cpp) отключает эту текстуру до обратного барьера, в том числе при неполном кадровом буфере. Перед чтением компоновщик заново привязывает текстуру. Другие вызовы сохраняют доступ к собственной цели. Для общих контекстов [определение драйвера](../ports/gles/egl_probe.cpp) не требует пробного чтения кадра. [Тест GLES](../tests/graphics_gles_model_texture.cpp) чередует две внешние цели, проверяет их содержимое со стороны хоста, отказ без привязки и со своей текстурой рендерера, затем продолжает вывод в собственную цель.

С 0.3018 каркасный кадр GLES3 очищает только цвет. При первом запуске каркаса текстура глубины отсутствует. Заливка добавляет D24 к той же цели. Переключение режимов при том же размере сохраняет текстуру, изменение размера в режиме каркаса освобождает её. После заливки приватная глубина отбрасывается через glInvalidateFramebuffer при наличии функции. Это позволяет тайловым GPU избежать записи глубины в память. Цвет остаётся доступен для чтения и показа. Меньшие сетки повторно используют начало буфера индексов рёбер. [Тест переключений и счётчиков](../tests/graphics_gles_preview_depth.inc).

[English](MODEL_TEXTURE.md) · [Указатель API](API_INDEX.ru.md) · [Импорт GLB](FVM_BITMAP_SET_MODEL_GLB.ru.md) · [BitmapData.drawModel3D](AVM2_BITMAPDATA_DRAW_MODEL_3D.ru.md)

Нативный композитор с контекстом EGL OpenGL ES 3 получает текстуру сохранённой модели напрямую. Рендерер создаёт отдельную поверхность pbuffer и контекст GLES3 в группе совместного доступа хоста. Хост владеет окном, выполняет композицию и смену буферов. Первый барьер GPU упорядочивает чтение предыдущего кадра хостом и перезапись текстуры, второй — отрисовку и новое чтение хостом. Этот путь обходится без промежуточного кадра в CPU, передачи пикселей и ожидания барьера на CPU. Драйвер может блокировать вызов. При создании также нет пробного чтения. Программный драйвер EGL продолжает работать на CPU.

Подключите `<flashvm/model_texture.h>` и библиотеку FlashVM. Хост предоставляет собственный контекст EGL, заполненный BitmapData и композитор GLES. Размеры и режим альфа-канала берутся из BitmapData. У метода AS3 drawModel3D остаётся свой путь с публикацией доступных для чтения пикселей. Рабочий стол SDL пока не выполняет прямую композицию этой текстуры.

## fvm_model_texture_open

```c
FVM_Result fvm_model_texture_open(FVM_ModelTexture **out);
```

Открыть один раз в потоке с текущим контекстом EGL GLES3 хоста. Непрозрачный рендерер владеет контекстом производителя, целью RGBA8/D24, шейдером и кешем модели. Указатели VM не сохраняются. Исходные дисплей и контекст должны дожить до закрытия. Все операции последовательны в этом потоке. Успех возвращает новый дескриптор. Нулевой выход недопустим. Без контекста, общего доступа, синхронизации, библиотек или поддержки GLES при сборке возвращается [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48). Ошибка выделения рендерера даёт [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). При отказе выход неизменен.

## fvm_model_texture_draw

```c
FVM_Result fvm_model_texture_draw(FVM_ModelTexture *renderer,
    FVM_Context *context, FVM_Object *bitmap, const double *camera,
    int wire, unsigned int *texture);
```

Используйте исходный контекст EGL в свободном потоке владельца VM. Удерживайте корень BitmapData до возврата. Пять double задают углы yaw и pitch в градусах (модуль до 3600), радиус в пикселях (1–1024), центр X и Y в пикселях сверху вниз (модуль до 4096). Wire 0 выводит освещённые грани, 1 — голубые рёбра. Ограничения геометрии и числа проб общие с моделью AS3. Даже при полном выходе модели за экран очищается вся цель. Автоматического перехода на CPU нет.

При [FVM_OK](../include/flashvm/flashvm.h#L44) **заново привяжите** полученное имя к GL_TEXTURE_2D после каждого кадра, даже если имя прежнее. Формат RGBA8 с прямой альфой, сверху v=1. Нельзя менять текстуру или параметры, удалять её или обращаться из другого контекста. Изображение доступно до следующей попытки либо закрытия. Пиксели BitmapData неизменны. Ошибки не меняют выходную переменную. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) указывает на ошибку камеры, флага, указателя, изображения, владельца либо текущего контекста. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает отсутствие модели. [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) — превышение числа проб или отключённый драйвер. [FVM_ERROR](../include/flashvm/flashvm.h#L45) — сбой драйвера или синхронизации. После него создайте рендерер заново.

## fvm_model_texture_close

```c
void fvm_model_texture_close(FVM_ModelTexture *renderer);
```

Завершите выдачу команд чтения, отвяжите текстуру от привязок и буферов хоста. Закройте рендерер при текущем исходном контексте. Дескриптор больше не действует. Null допустим. Дисплей и окно сохраняются.

## Применение в хосте

```c
FVM_ModelTexture *view = NULL;
unsigned int color = 0;
double camera[5] = {0, 0, 120, 298, 159};
if (fvm_model_texture_open(&view) == FVM_OK) {
    if (fvm_model_texture_draw(view, context, bitmap, camera, 0, &color) == FVM_OK) {
        glBindTexture(GL_TEXTURE_2D, color);
        /* Здесь хост выдаёт команды отрисовки. */
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    fvm_model_texture_close(view);
}
```

При смене камеры в интерактивном хосте сохраняйте дескриптор открытым. [Исполняемый тест хоста](../tests/graphics_gles_model_texture.cpp) считывает итоговую текстуру только для сверки. Он проверяет 100 чередующихся положений, каркас, очистку за экраном, сохранение привязок хоста, отказ без исходного контекста и сохранение пикселей BitmapData.

[Заголовок](../include/flashvm/model_texture.h) · [Рендерер](../src/capi/model_texture.cpp) · [Барьеры](../ports/gles/egl_shared.cpp) · [Вывод GLES](../src/capi/gles/preview.cpp).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_ERROR` | enum constant | [include/flashvm/flashvm.h:45](../include/flashvm/flashvm.h#L45) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_model_texture_close` | function | [include/flashvm/model_texture.h:49](../include/flashvm/model_texture.h#L49) |
| `fvm_model_texture_draw` | function | [include/flashvm/model_texture.h:41](../include/flashvm/model_texture.h#L41) |
| `fvm_model_texture_open` | function | [include/flashvm/model_texture.h:24](../include/flashvm/model_texture.h#L24) |
| `FVM_ModelTexture` | struct | [src/capi/model_texture.cpp:23](../src/capi/model_texture.cpp#L23) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
