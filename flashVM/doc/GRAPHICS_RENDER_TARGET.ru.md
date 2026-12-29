# Эталонное рисование в текстуру (R16)

[English](GRAPHICS_RENDER_TARGET.md) · [Рисование](GRAPHICS_DRAW.ru.md) · [Выборка текстур](GRAPHICS_AGAL_TEXTURE.ru.md) · [Двухпроходный туториал C90](../examples/embedding/graphics_draw/README.ru.md)

Текстура может быть выходом одного прохода и входом выборки другого.
Эталонный CPU использует обычный индексированный растеризатор треугольников
и имеющийся реестр текстур, а не второй движок рисования.
Этот нативный интерфейс областей предназначен для переносимых хостов;
полная семантика render targets ActionScript Context3D пока не заявлена.

## Жизненный цикл

1. Настроить backbuffer и создать живую RGBA8/RGBA16F-текстуру (2D или cube).
2. [Выбрать грань](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE.ru.md) или [многовыборочную область](FVM_GRAPHICS_DEVICE_SET_RENDER_TEXTURE_MULTISAMPLE.ru.md). Выбирается
   mip 0 и viewport по размеру грани. Необязательная временная D24S8 отделена
   от backbuffer и учитывается в лимите байтов устройства.
3. [Очистить](FVM_GRAPHICS_DEVICE_CLEAR_REFERENCE.ru.md) или
   [нарисовать](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES.ru.md). Каждая успешная
   операция публикует цвет непосредственно в грань. Общий растеризатор
   использует рабочие копии; цвет и необязательная depth/stencil
   публикуются только при успехе.
4. [Вернуться на back](FVM_GRAPHICS_DEVICE_SET_RENDER_BACK.ru.md), привязать
   текстуру к fs и выполнить следующий проход. Чтение выбранной цели
   активным шейдером отклоняется до растеризации, даже если все фрагменты
   не проходят depth. Неиспользуемый слот с этой текстурой допустим.
5. Выполнить обычный present. Front readback всегда размера backbuffer.
   Успешные present, configure, dispose цели или потеря устройства завершают
   область; отказ провайдера не завершает её.

## Состояние и пределы

Область заимствует токен текстуры. Собственные временные массивы — D24S8 и дополнительные пробы цвета;
выход из области освобождает их и возвращает прежние pipeline и
stencil backbuffer. Цвет текстуры сохраняется. Изначально полный viewport
и выключенный scissor. Остальные поля pipeline наследуются из предыдущей
области, кроме depth/stencil при их отключении. Изменения в области не
затрагивают сохранённое состояние backbuffer. Повторный выбор создаёт новую
D24S8: сохранение её содержимого между областями не обещано. Геометрия,
программа, константы и слоты текстур общие. Другие грани и mip неизменны.
Не заявлены неявная генерация mip, MRT,
аппаратная цель и попиксельное совпадение с Adobe. [Обёртка ActionScript](AVM2_CONTEXT3D_SET_RENDER_TO_TEXTURE.ru.md) использует эту область и проверку первой очистки. Поздние правила clear/сохранения depth относятся к R27; полная историческая семантика глобального pipeline при переключении целей пока не заявлена.

[Нативная регрессия](../tests/graphics_render_target.c) проверяет точные
пиксели 2D и cube, изоляцию D24S8, откат второго неверного треугольника,
обратную связь, отказ бюджета/resize, dispose, present и потерю устройства.

Размеры цели определяет [fvm_graphics_device_render_size](FVM_GRAPHICS_DEVICE_RENDER_SIZE.ru.md); размеры front остаются прежними. Однопробная отрисовка вызывает разовые C API; [области 2x/4x/8x](GRAPHICS_MULTISAMPLE.ru.md) сохраняют независимые пробы и делают resolve после успешных draw, используя тот же растеризатор.

[Копия активной поверхности](FVM_GRAPHICS_DEVICE_COPY_RENDER_TARGET.ru.md) читает текущий back или выбранную грань без present и без изменения цели. Не путать с readback front.

[RGBA16F, 0.2826](GRAPHICS_AGAL2.ru.md#half-scope-02826) — только CPU. Текстура сохраняет собственный физический формат.

[fvm_graphics_device_draw_triangles_mrt_ex](FVM_GRAPHICS_DEVICE_DRAW_TRIANGLES_MRT_EX.ru.md) — 0.2827, независимые маски и смешивание, необязательные массивы проб MSAA.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_draw_triangles_mrt_ex` | function | [include/flashvm/graphics_render_mrt_ex.h:56](../include/flashvm/graphics_render_mrt_ex.h#L56) |
| `fvm_graphics_device_render_size` | function | [include/flashvm/graphics_target.h:54](../include/flashvm/graphics_target.h#L54) |
<!-- source-links:end -->
