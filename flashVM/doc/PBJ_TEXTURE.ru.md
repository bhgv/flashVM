# Представления конечных float-текстур

[English](PBJ_TEXTURE.md) · [Текстурный план](PBJ_SAMPLE_PLAN.ru.md) · [C API](FVM_PBJ_TEXTURE_SAMPLE.ru.md)

[FVM_PbjTextureView](../include/flashvm/pbj_texture.h#L29) заимствует плотно упакованные по строкам конечные float-ячейки с 1–4 каналами. Размеры положительны и ограничены 2^23 ради точности полупикселя float; cell_count равен ровно width × height × channels. Без декодера файлов изображений, VM, графического бэкенда и выделения памяти.

Координаты в пиксельных единицах, первый центр (0.5, 0.5). Nearest выбирает floor, linear интерполирует четыре соседних центра. CLAMP продолжает крайние пиксели; ZERO возвращает ноль для центра за пределами прямоугольника, ограничивая участвующие отсчёты краем для внутреннего центра. Политики явные, потому что ShaderJob и ShaderFilter могут различаться. Это конечный переносимый профиль, не доказательство исторической GPU-точности. Неконечные координаты или участвующие ячейки отвергаются, сохраняя выход.

См. [реализацию](../src/capi/pbj_texture.c), [тесты](../tests/pbj_texture.c), [туториал](../examples/embedding/pbj_sample_plan/README.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_PbjTextureView` | struct | [include/flashvm/pbj_texture.h:29](../include/flashvm/pbj_texture.h#L29) |
<!-- source-links:end -->
