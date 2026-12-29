# Нативное разовое эталонное рисование в текстуру (R16)

[English](GRAPHICS_RENDER_TEXTURE.md) · [Общий растр](GRAPHICS_DRAW.ru.md) · [Текстуры RGBA8](GRAPHICS_TEXTURE.ru.md) · [Урок C90](../examples/embedding/graphics_draw/README.ru.md)

Render-to-texture (RTT) делает нарисованное изображение доступным другому шейдеру. В дальнейшем это пригодится для камер, теневых карт, обработки текстур, внеэкранного UI. Реализация предоставляет общую CPU-примитиву цвета, а не аппаратный драйвер. Постоянный выбор — отдельная область.

[`fvm_graphics_device_draw_triangles_to_texture`](../include/flashvm/graphics_draw.h#L108) принимает живую свою текстуру (2D или cube), явную грань и mip от нуля, типизированный индексный буфер и диапазон треугольников. Использует ту же выбранную пару AGAL, вершины, константы, слоты текстур, отсечение, перспективные varying, маски цвета и смешивание, что и backbuffer. Декодер и растеризатор единственные. По умолчанию viewport занимает всю цель; необязательный снимок pipeline точного размера задаёт viewport, scissor, culling, blend и маску RGBA в пределах цели. Текущее состояние pipeline backbuffer не копируется неявно. Depth test/write отклоняются, stencil отключён в этом цветовом входе.

До чтения проверяются цель, диапазон геометрии и pipeline. Ноль треугольников возвращает OK после этой проверки без шейдера, callback и учёта работы. Для непустого пакета нужны выбранная загруженная программа, совпадающие слоты текстур и callback чтения геометрии провайдера. Любой используемый слот с **самим объектом цели**, даже другой гранью/mip, отклоняется (запрет обратной связи чтения/записи). Неиспользуемый слот цели допустим.

Читается одна закрытая плотная копия выбранного mip, растеризуется и публикуется одним транзакционным вызовом upload. По ABI провайдер при ошибке upload сохраняет прежние данные. Любая более ранняя ошибка геометрии, чтения, арифметики, бюджета или остановки отбрасывает scratch. Не меняются другие грани, mip, back/front, depth/stencil, pipeline и present_id. Не требуется настройка backbuffer или таблица копии поверхности. Постоянная текстура уже учтена в бюджете; временная память ограничена размером проверенного mip. Необязательный учёт использует те же пределы треугольников, проб/текселей и две копии цвета с округлением по 4096 байт, что backbuffer.

Выход остаётся обычной текстурой RGBA8, доступной [fvm_graphics_texture_bind](FVM_GRAPHICS_TEXTURE_BIND.ru.md) и [AGAL tex](GRAPHICS_AGAL_TEXTURE.ru.md). [fvm_graphics_texture_read](FVM_GRAPHICS_TEXTURE_READ.ru.md) синхронно копирует полный подресурс для CPU; не выделяет память, не выдаёт память провайдера.

[Нативная регрессия](../tests/graphics_render_texture_fixture.inc) проверяет рисование без backbuffer, изоляцию mip и грани куба, неизменность бюджета/present, неверный второй треугольник, остановку, границы/маски pipeline, обратную связь и выборку результата во втором рисовании. Пример C90 выдаёт тот же точный RGBA после второго прохода.

В примитиву не включены MSAA, resolve, автоматическое построение mip и реальные FBO/image-view GPU. Они смогут использовать общую цветовую примитиву и её тесты без второго CPU-растеризатора.

[Вариант с явной D24S8](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_TO_TEXTURE_DEPTH.ru.md) допускает depth/stencil с инициализированным хранилищем вызывающего размера выбранного mip. Цвет и глубина публикуются одной транзакцией; вызывающий может повторно использовать depth между вызовами. Область цели использует этот вариант.

Теперь также доступна [нативная область цели](GRAPHICS_RENDER_TARGET.ru.md), использующая эти разовые C API; [AS3-привязка](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) управляет выбором и проверкой первой очистки.

С 0.2823 отдельная [MRT-транзакция](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT2.ru.md) допускает смесь конечных уровней RGBA16F и RGBA8 со [смешиванием с 0.2825](GRAPHICS_AGAL2.ru.md#half-blend-02825). Выбор грани и MSAA — [RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_to_texture` | function | [include/flashvm/graphics_draw.h:108](../include/flashvm/graphics_draw.h#L108) |
| `fvm_graphics_texture_bind` | function | [include/flashvm/graphics_sampler.h:109](../include/flashvm/graphics_sampler.h#L109) |
| `fvm_graphics_texture_read` | function | [include/flashvm/graphics_texture.h:143](../include/flashvm/graphics_texture.h#L143) |
<!-- source-links:end -->
