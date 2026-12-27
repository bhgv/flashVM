# fvm_pbj_float_rgba8

[English](FVM_PBJ_FLOAT_RGBA8.md) · [Сетка PBJ](PBJ_GRID.ru.md) · [Пример](../examples/embedding/pbj_rgba/README.ru.md)

Заголовок: [flashvm/pbj_rgba.h](../include/flashvm/pbj_rgba.h).

Преобразует упакованную конечную float-сетку с тремя (RGB) либо четырьмя (RGBA) каналами в прямой RGBA8. Передайте положительное sample_count, ровно sample_count × channels входных ячеек и ровно sample_count × 4 выходных байтов. Вход и выход не пересекаются. transparent=0 делает результат непрозрачным; RGB всегда задаёт альфу 255.

Каждая конечная ячейка ограничивается [0,1] и округляется до ближайшего байта, половины вверх. Неверные размеры, переполнение либо неконечная ячейка возвращают [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) до изменения выхода. Без выделения памяти, VM, рендерера и зависимости от ОС. Адаптер BitmapData отдельно применяет существующие правила округления по альфе и запроса вывода.

См. [реализацию](../src/capi/pbj_rgba.c), [нативные тесты](../tests/pbj_rgba.c) и [ShaderJob SWF 10](AVM2_SWF10_SHADER_JOB.ru.md). Совместимость с историческим округлением PBJ/GPU и premultiplied alpha для произвольных программ не заявляется.

Для входа со строковым шагом и отсечённого выхода см. [fvm_pbj_rgba8_texture](FVM_PBJ_RGBA8_TEXTURE.ru.md) и [fvm_pbj_float_rgba8_region](FVM_PBJ_FLOAT_RGBA8_REGION.ru.md).

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_pbj_float_rgba8` | function | [include/flashvm/pbj_rgba.h:28](../include/flashvm/pbj_rgba.h#L28) |
| `fvm_pbj_float_rgba8_region` | function | [include/flashvm/pbj_rgba.h:61](../include/flashvm/pbj_rgba.h#L61) |
| `fvm_pbj_rgba8_texture` | function | [include/flashvm/pbj_rgba.h:45](../include/flashvm/pbj_rgba.h#L45) |
<!-- source-links:end -->
