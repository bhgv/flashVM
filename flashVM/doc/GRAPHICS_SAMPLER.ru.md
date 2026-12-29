# Переносимый эталонный сэмплер RGBA8

[English](GRAPHICS_SAMPLER.md) · [Хранилище](GRAPHICS_TEXTURE.ru.md) · [Пример C89](../examples/embedding/graphics_textures/README.ru.md)

Нативная эталонная CPU-выборка использует проверенную плотную разметку RGBA8 и необязательный callback чтения буферов геометрии. Работает без окна и настроенной поверхности рисования. Не создаёт GPU-объекты, не модифицирует текстуру, не строит mip-уровни и не расширяет ABI провайдера.

Инициализация [`FVM_GraphicsSamplerState`](../include/flashvm/graphics_sampler.h#L60) через [`fvm_graphics_sampler_init`](../include/flashvm/graphics_sampler.h#L72): clamp обеих осей, ближайший тексель, уровень ноль. Проверяются точный `struct_size` и все селекторы. Координаты и явный LOD конечны. Начало нормированных координат грани сверху слева, U вправо, V вниз. Clamp ограничивает координату [0,1]; repeat сначала вычитает её floor. Nearest выбирает floor(U*width), floor(V*height) с обработкой краёв. Linear использует центры текселей: U*width-0.5 и V*height-0.5, интерполирует четыре соседних текселя и отдельно адресует каждый индекс (в том числе через границу повтора). Каждый байт RGBA делится на 255; без sRGB-преобразования, premultiply и коррекции альфы. Результат — четыре float в [0,1].

Режимы mip: NONE выбирает уровень ноль; NEAREST округляет явно заданный LOD до ближайшего уровня (половина вверх); LINEAR смешивает соседние уровни. LOD ограничивается доступной цепочкой. Linear по текселям вместе с linear по mip даёт трилинейную фильтрацию. Нет неявных производных координат, анизотропии или автоматического построения mip.

Вызов с номером грани принимает 0 для 2D и 0..5 для cube. Вызов по направлению куба требует CLAMP обеих осей, шесть квадратных граней и конечный ненулевой XYZ. Проекция идёт на максимальную по модулю компоненту (при равенстве X, затем Y, затем Z). M — модуль доминирующей компоненты; нормированные координаты получаются из числителей по формуле (числитель/M+1)/2:

| Грань | Числитель U | Числитель V |
| --- | --- | --- |
| +X (0) | -Z | -Y |
| -X (1) | Z | -Y |
| +Y (2) | X | Z |
| -Y (3) | X | -Z |
| +Z (4) | X | -Y |
| -Z (5) | -X | -Y |

Билинейная выборка остаётся в выбранной грани, без сглаживания швов куба. Явная выборка грани допускает repeat и для куба.

Вызовы синхронны, только в потоке владельца устройства; callback провайдера не должен повторно входить в устройство. Нет выделения памяти, удержания указателей или записи поверхности. До восьми чтений по 4 байта на отсчёт. Неверный ввод, старый/чужой/неподходящий токен или селектор возвращает [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47). Без callback чтения — [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48); ошибки провайдера возвращаются без изменений. Выход выборки при любой ошибке неизменен.

- [fvm_graphics_sampler_init](FVM_GRAPHICS_SAMPLER_INIT.ru.md)
- [fvm_graphics_texture_sample_face](FVM_GRAPHICS_TEXTURE_SAMPLE_FACE.ru.md)
- [fvm_graphics_texture_sample_cube](FVM_GRAPHICS_TEXTURE_SAMPLE_CUBE.ru.md)

[Пиксельные тесты и провайдер](../tests/graphics_sampler_fixture.inc) проверяют фильтрацию, mip, ориентацию куба, отрицательные координаты, пределы и внедрённый отказ чтения. [AGAL tex и нативные/гостевые привязки](GRAPHICS_AGAL_TEXTURE.ru.md) используют эту примитиву; [Разовый нативный цветовой RTT](GRAPHICS_RENDER_TEXTURE.ru.md) доступен; постоянная цель AS3, RTT глубина/stencil, автоматический LOD, GPU и историческое совпадение пикселей открыты.

С 0.2822 [RGBA16F](GRAPHICS_TEXTURE.ru.md#rgba16f-storage-02822) выбирает конечные half-значения вместо нормировки байтов. До восьми чтений по 8 байт, прежние адресация/фильтр/mip; интерполяция double, выход float. Без байтового преобразования, нормировки или clamp.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_sampler_init` | function | [include/flashvm/graphics_sampler.h:72](../include/flashvm/graphics_sampler.h#L72) |
| `fvm_graphics_texture_sample_cube` | function | [include/flashvm/graphics_sampler.h:99](../include/flashvm/graphics_sampler.h#L99) |
| `fvm_graphics_texture_sample_face` | function | [include/flashvm/graphics_sampler.h:87](../include/flashvm/graphics_sampler.h#L87) |
| `FVM_GraphicsSamplerState` | struct | [include/flashvm/graphics_sampler.h:60](../include/flashvm/graphics_sampler.h#L60) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
