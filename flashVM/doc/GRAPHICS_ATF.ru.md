# Импорт старого raw ATF (R14)

[English](GRAPHICS_ATF.md) · [Заголовок C](../include/flashvm/graphics_atf.h) · [Пример](../examples/embedding/graphics_atf/README.ru.md)

Adobe Texture Format объединяет альтернативные GPU-кодировки одной mip-цепочки.
Эталонное устройство импортирует **старый raw без номера версии**: формат 3
(DXT1 RGB) или 5 (DXT5 RGBA), без внешнего декодера и GPU.
См. [конвертер Adobe DDS-to-ATF](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
для структуры и порядка граней, [Khronos Data Format, глава 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
для правил цвета и альфы BC. Здесь собственная реализация и фикстуры.

24-битная длина BE не включает первые шесть байтов. Следующие четыре —
флаги граней/формата, степени ширины/высоты не больше 11 и положительное
число mip не больше полной цепочки. Для каждой грани идут уровни с тремя
raw-диапазонами с длиной: DXT, PVRTC, ETC1. Проверяются все длины, включая
ненулевые пропущенные альтернативы, декодируется только DXT. Нулевой DXT
любого объявленного уровня не поддержан. Куб квадратный; старый порядок
минус-плюс переводится в общий плюс-минус. Строки декодируются в порядке
хранения, с обрезкой до логического размера даже для 1x1 и 2x2 mip.

RGB565 разворачивается, используется детерминированная целая интерполяция
и прямой RGBA8 (DXT1 непрозрачен, включая чёрный четвёртый селектор; у BC3
альфа независима от цвета). Округление GPU может отличаться.
Разбор без выделения, допустим ATF-префикс большего стабильного буфера.
Загрузка создаёт одну временную копию всей целевой текстуры, читает старый
mip-хвост при необходимости, декодирует все уровни и выполняет одну
атомарную загрузку провайдера. Промежуточные подресурсы не публикуются.
Вызывающий ограничивает scratch; учёт удерживаемой памяти и токены не
меняются. После успеха выбранная MSAA-цель помечается dirty для ленивого
разворачивания цвета.

- [fvm_graphics_atf_probe](FVM_GRAPHICS_ATF_PROBE.ru.md) — метаданные и точный префикс.
- [fvm_graphics_texture_upload_atf](FVM_GRAPHICS_TEXTURE_UPLOAD_ATF.ru.md) — атомарное декодирование и upload.
- [Нативный тест](../tests/graphics_atf.c) — независимые блоки, режимы альфы, хвост mip, куб, ошибки и лимиты.

Логические DXT1/DXT5-текстуры требуют совпадающего формата ATF; обычная RGBA допускает конверсию обоих. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) поддерживает синхронный DXT1. Расширенный ATF, JPEG XR/LZMA, PVRTC/ETC, разреженный стриминг, COMPRESSED_ALPHA, async, историческая приёмка и GPU-сжатое хранилище остаются открытыми.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:52](../include/flashvm/graphics_atf.h#L52) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:71](../include/flashvm/graphics_atf.h#L71) |
<!-- source-links:end -->
