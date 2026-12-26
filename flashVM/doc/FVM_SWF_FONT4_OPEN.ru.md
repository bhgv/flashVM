# fvm_swf_font4_open

[English](FVM_SWF_FONT4_OPEN.md) · [AVM2](AVM2_SWF10_FONT4.ru.md) · [Раскладка](TEXT_LAYOUT.ru.md)

Открывает встроенный OpenType CFF из записи DefineFont4 в памяти. Хост может проверить глифы и разложить текст подписи ещё до запуска VM. Интерпретатор и нативный JIT обращаются к этой же функции C89 через реализацию Font.

```c
#include <flashvm/swf_font4.h>

FVM_Result fvm_swf_font4_open(const unsigned char *body, size_t size,
                              double pixels, FVM_SWFFont4 *out);
```

| Аргумент | Назначение |
|---|---|
| body | Заимствованные байты с младшего байта идентификатора символа. Передайте распакованное тело тега без заголовка записи SWF. |
| size | Точное число байтов, включая идентификатор, флаги, нуль после имени и данные OpenType. |
| pixels | Размер в пикселях больше нуля и не больше 4096. |
| out | Обязательная отдельная структура результата. Перед повторным использованием освободите предыдущий шрифт. |

При [`FVM_OK`](../include/flashvm/flashvm.h#L44) поля `id`, `bold` и `italic` содержат копии значений. Указатель `name` ссылается на строку UTF-8 с завершающим нулём внутри **body**. Скопируйте имя до освобождения буфера. Дескриптор `font` владеет собственной копией байтов. В каждый момент с ним работает один поток. Вызовите [`fvm_font_destroy`](../include/flashvm/font.h#L69) ровно один раз. Функция синхронно выделяет нативную память, не входит в VM, не вызывает GC и не ищет системные шрифты.

```c
#include <flashvm/swf_font4.h>

/* EN: Return a glyph index, or zero on failure or absence.
 * RU: Вернуть индекс глифа либо ноль при ошибке или отсутствии. */
unsigned int lookup_a(const unsigned char *body, size_t size)
{
    FVM_SWFFont4 face;
    unsigned int glyph;
    if (fvm_swf_font4_open(body, size, 20, &face) != FVM_OK)
    {
        return 0;
    }
    glyph = fvm_font_char(face.font, 65);
    fvm_font_destroy(face.font);
    return glyph;
}
```

## Ошибки и ограничения

При ошибке функция обнуляет переданную структуру. [`FVM_INVALID_ARGUMENT`](../include/flashvm/flashvm.h#L47) означает неверный аргумент, нулевой ID, занятые резервные биты, ошибку в имени (1–255 байтов UTF-8), обрезанные или пересекающиеся таблицы либо ошибку открытия данных. [`FVM_UNSUPPORTED`](../include/flashvm/flashvm.h#L48) возвращается для системного шрифта без данных, отключённого модуля шрифтов, более 256 таблиц или более 32 МиБ данных шрифта. [`FVM_OUT_OF_MEMORY`](../include/flashvm/flashvm.h#L46) означает нехватку памяти.

[Загрузчик](../src/swf/font4.cpp) проверяет каталог OTTO, уникальность и непересечение непустых таблиц, Unicode cmap, CFF, head, maxp, OS/2 и post. Нужна пара hhea и hmtx либо набор vhea, vmtx и VORG. FreeType открывает шрифт и выбирает Unicode. Полная проверка программ каждого глифа не выполняется. Версию SWF и внешнюю длину тега проверяет вызывающий код.

[Заголовок](../include/flashvm/swf_font4.h) · [API шрифта](../include/flashvm/font.h) · [Тест C с двумя строками и независимым контуром](../tests/swf_font4.c) · [Урок AS3](../examples/actionscript/swf10_font4/README.ru.md)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_font_char` | function | [include/flashvm/font.h:93](../include/flashvm/font.h#L93) |
| `fvm_font_destroy` | function | [include/flashvm/font.h:69](../include/flashvm/font.h#L69) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_swf_font4_open` | function | [include/flashvm/swf_font4.h:34](../include/flashvm/swf_font4.h#L34) |
| `FVM_SWFFont4` | struct | [include/flashvm/swf_font4.h:16](../include/flashvm/swf_font4.h#L16) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
