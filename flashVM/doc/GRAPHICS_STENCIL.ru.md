# Эталонные операции stencil (R16)

[English](GRAPHICS_STENCIL.md) · [Поверхность D24S8](GRAPHICS_DEPTH.ru.md) · [AS3](AVM2_CONTEXT3D_STENCIL.ru.md) · [Пример C90](../examples/embedding/graphics_depth/README.ru.md)

Stencil — беззнаковый байт рядом с 24-битной глубиной. Приложение может
помечать области, комбинировать маски или считать покрытие треугольников без
записи цвета. Общий эталонный растеризатор копирует независимые записи
лицевых (по часовой стрелке экрана) и обратных граней. Culling отбрасывает
треугольники до изменений проб. При D24S8 stencil работает и без depth test/write.

Порядок эталона FlashVM: сравнение глубины, затем (при её pass) сравнение
маскированных reference OP stored. Для каждого исхода выбирается операция;
AGAL discard сохраняет все поверхности. Запись цвета и глубины требует
обоих pass. При отказе с KEEP фрагмент можно пропустить. Каждое обновление
объединяет новый и прежний байт по маске записи.

| Операция | Новый байт до write-mask |
| --- | --- |
| KEEP | Прежний байт |
| ZERO | 0 |
| SET | Reference |
| INVERT | Побитное дополнение |
| INCREMENT_SATURATE / DECREMENT_SATURATE | Увеличение/уменьшение в 0..255 |
| INCREMENT_WRAP / DECREMENT_WRAP | Увеличение/уменьшение по модулю 256 |

Маски дают независимые битовые поля. Clear применяет маску поверхностей,
не draw write-mask. При успешном configure reference 0, обе маски 255,
грани ALWAYS/KEEP/KEEP/KEEP. Дополнительной памяти пикселей сверх D24S8
нет. Пакет по-прежнему атомарно публикует scratch цвета и D24S8, а бюджет
учитывает копирование, даже если активен только stencil. Старые ABI таблиц
провайдеров не изменены.

## API

- [fvm_graphics_device_set_stencil_actions](FVM_GRAPHICS_DEVICE_SET_STENCIL_ACTIONS.ru.md)
- [fvm_graphics_device_set_stencil_reference](FVM_GRAPHICS_DEVICE_SET_STENCIL_REFERENCE.ru.md)
- [fvm_graphics_device_get_stencil](FVM_GRAPHICS_DEVICE_GET_STENCIL.ru.md)

Только эталон CPU. NONE не редактирует ни одну грань; точное поведение Adobe
(NONE, направление обхода, края) и реальный GPU требуют проверки.
Нет MSAA и stencil для render-to-texture. [Нативный тест](../tests/graphics_depth.c).

При выбранной [нативной области текстуры](GRAPHICS_RENDER_TARGET.ru.md) операции clear/draw, pipeline и depth/stencil обращаются к этой цели. Readback читает front, успешные present и configure завершают область.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_device_get_stencil` | function | [include/flashvm/graphics_stencil.h:79](../include/flashvm/graphics_stencil.h#L79) |
| `fvm_graphics_device_set_stencil_actions` | function | [include/flashvm/graphics_stencil.h:62](../include/flashvm/graphics_stencil.h#L62) |
| `fvm_graphics_device_set_stencil_reference` | function | [include/flashvm/graphics_stencil.h:71](../include/flashvm/graphics_stencil.h#L71) |
<!-- source-links:end -->
