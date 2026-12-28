# Импорт старого raw ATF (R14)

[English](GRAPHICS_ATF.md) · [Заголовок C](../include/flashvm/graphics_atf.h) · [Пример](../examples/embedding/graphics_atf/README.ru.md)

Adobe Texture Format объединяет альтернативные GPU-кодировки одной mip-цепочки.
Эталонное устройство импортирует **старый raw без номера версии**: формат 3
(непрозрачный DXT1/ETC1 RGB) или 5 (DXT5 либо двойной ETC1 RGBA), без внешнего декодера и GPU.
См. [конвертер Adobe DDS-to-ATF](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp)
для структуры и порядка граней, [Khronos Data Format, глава 18](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf)
для правил цвета и альфы BC. Здесь собственная реализация и фикстуры.

24-битная длина BE не включает первые шесть байтов. Следующие четыре —
флаги граней/формата, степени ширины/высоты не больше 11 и положительное
число mip не больше полной цепочки. Для каждой грани идут уровни с тремя
raw-диапазонами с длиной: DXT, PVRTC, ETC1. Проверяются все длины, включая
ненулевые пропущенные альтернативы. Предпочитается полный DXT; для тегов 3 и 5 при отсутствии DXT у любой грани/mip допускается полный ETC1. Представления не смешиваются. PVRTC не декодируется. Куб квадратный; старый порядок
минус-плюс переводится в общий плюс-минус. Строки декодируются в порядке
хранения, с обрезкой до логического размера даже для 1x1 и 2x2 mip.

RGB565 разворачивается, используется детерминированная целая интерполяция
и прямой RGBA8 (DXT1 непрозрачен, включая чёрный четвёртый селектор; у BC3
альфа независима от цвета). Округление GPU может отличаться. ETC1 использует [Khronos Data Format, главу 21](https://registry.khronos.org/DataFormat/specs/1.4/dataformat.1.4.pdf#page=248): individual/differential, flip, два RGB-цвета, восемь таблиц, плоскости селекторов BE по столбцам и ограничение компонент; alpha=255 для тега 3. В теге 5 на грань/mip идут две полные плоскости: сначала блоки RGB, затем блоки альфы (не чередуются). Альфа — красный канал второй декодированной плоскости RGB; правила блоков работают независимо. Разметку подтверждают [конвертер Adobe](https://github.com/adobe/dds2atf/blob/cbc479be2e77daa273306161af571f8255aec78d/pvr2atfcore.cpp), [загрузка OpenFL](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/textures/Texture.hx) и [сэмплер OpenFL](https://github.com/openfl/openfl/blob/c7d2ab50fff75491070ecbc131b761ba25e82c46/src/openfl/display3D/_internal/AGALConverter.hx). Нет дополнительного выделения на целую плоскость. Выход дифференциального цвета за 0..31 отклоняется при upload до публикации. Probe проверяет только разметку и полноту выбранного представления, не содержимое блоков; это сохраняет учёт работы гостя до декодирования.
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

Логические DXT1/DXT5-текстуры требуют совпадающего формата ATF; обычная RGBA допускает конверсию обоих. [AS3 COMPRESSED](AVM2_TEXTURE_UPLOAD_COMPRESSED_TEXTURE_FROM_BYTE_ARRAY.ru.md) поддерживает синхронный raw ATF 3 (DXT1 либо полный ETC1). Расширенный ATF, JPEG XR/LZMA, PVRTC, разреженный стриминг, гостевой COMPRESSED_ALPHA, async, историческая приёмка и GPU-сжатое хранилище остаются открытыми. [Справочник Adobe API](https://help.adobe.com/en_US/FlashPlatform/reference/actionscript/3/flash/display3D/Context3DTextureFormat.html#COMPRESSED_ALPHA) относит COMPRESSED_ALPHA к FP11.4/AIR 3.4 (R23), не FP11.0/SWF13; гостевой базовый допуск неизменен.

[Тест ETC1](../tests/graphics_atf_etc_fixture.inc): точные цвета всех таблиц, разбиения, куб, 1×1, выбор полного представления и откат при неверных цветах в позднем mip. [Независимый тест Mesa](../tests/graphics_atf_etc_mesa.py) сравнивает 32 непрозрачных и 32 двухплоскостных пикселя с GL_OES_compressed_ETC1_RGB8_texture. На Linux с Python 3 и Mesa EGL/GLES2 выполнить:

```sh
python3 flashVM/tests/graphics_atf_etc_mesa.py
```

[Тесты двойного ETC1](../tests/graphics_atf_etc_alpha_fixture.inc) проверяют порядок независимых плоскостей, красную альфу, строку из двух блоков, обрезку куба/mip, несовместимые токены, точный лимит и поздний откат; [тест AGAL](../tests/graphics_agal_texture_fixture.inc) повторно использует логическую DXT5-текстуру после замены BC3 на двойной ETC1. Mesa llvmpipe: 64/64 точных пикселя. Код 77 — недоступный драйвер/расширение; это программный GL-эталон, не аппаратный бэкенд FlashVM.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_graphics_atf_probe` | function | [include/flashvm/graphics_atf.h:57](../include/flashvm/graphics_atf.h#L57) |
| `fvm_graphics_texture_upload_atf` | function | [include/flashvm/graphics_atf.h:80](../include/flashvm/graphics_atf.h#L80) |
<!-- source-links:end -->
