# SWF 13: FWS, CWS и ограниченный ZWS (R11)

[English](SWF13_ZWS.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) · [Урок с исходниками](../examples/actionscript/swf13_zws/README.ru.md)

## Формат

Первые восемь байтов имеют обычный смысл SWF: сигнатура, байт версии и
UI32 LE FileLength — несжатый размер с восьмибайтовым заголовком. Начиная
с SWF 13, ZWS содержит дополнительный UI32 длины сжатого потока, затем пять
байтов свойств LZMA1 и сам сырой сжатый поток. Длина не включает свойства
и первые 12 байтов; это не размер распакованного тела. ZWS не XZ и не
LZMA-alone.

## Общий C API

- [`fvm_swf_inspect`](../include/flashvm/swf.h#L49) проверяет контейнер и теги во временной памяти.
- [`fvm_load_memory`](../include/flashvm/flashvm.h#L90) принимает заимствованные байты, приводит к собственному
  каноническому FWS и заменяет старый фильм только после допуска.
- [`fvm_swf_info`](../include/flashvm/swf.h#L53), [`fvm_swf_stage_bounds`](../include/flashvm/swf.h#L45) и [`fvm_swf_root`](../include/flashvm/swf.h#L146) работают с
  одним каноническим фильмом; интерпретатор и JIT не имеют разных загрузчиков.

Существующий предел 64 МиБ по умолчанию или заданный лимит загрузки SWF
ограничивает объявленный выход; вход ZWS также должен помещаться в предел.
Словарь SDK отдельно не выделяется; таблица вероятностей оплачивается из
остатка бюджета и освобождается до разбора тегов. Неверные свойства,
длины, обрезанный или лишний сжатый хвост, ошибки range coding, неверное
число распакованных байтов и теги приводят к ошибке. Маркер конца или
точно завершённый поток без маркера допустимы только при точном потреблении
входа и формировании выхода.

## Граница совместимости

SWF 13 допускается для уже проверенного подмножества ABC и тегов. AUTO
выбирает профиль FP11.0 с [первыми API хода записи Socket](AVM2_OUTPUT_PROGRESS.ru.md); полной совместимости FP11.0
ещё нет. [Экспорт линкером](../../linker/swl_encode_zws.ru.md) преобразует готовый
FWS13 в ZWS13 без повышения его версии. Stage3D, последующие API/байткод, независимые
примеры кодера без маркера и платформенные тесты остаются отдельной работой.
Старые пути FWS/CWS не изменились, за исключением допуска новой версии.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_load_memory` | function | [include/flashvm/flashvm.h:90](../include/flashvm/flashvm.h#L90) |
| `fvm_swf_info` | function | [include/flashvm/swf.h:53](../include/flashvm/swf.h#L53) |
| `fvm_swf_inspect` | function | [include/flashvm/swf.h:49](../include/flashvm/swf.h#L49) |
| `fvm_swf_root` | function | [include/flashvm/swf.h:146](../include/flashvm/swf.h#L146) |
| `fvm_swf_stage_bounds` | function | [include/flashvm/swf.h:45](../include/flashvm/swf.h#L45) |
<!-- source-links:end -->
