# Точная версия SWLP1 и SWC-проекта

В SWL 0.3.57 все три функции принимают также [явные форматы AIR](swl_link_abc_movie_ex.ru.md) для SWF 44, 50 и 51. [Перенумерация ресурсов SWC](src/swc_dictionary.inc) происходит до сжатия.

[English](swl_link_abc_scene_ex.md) · [Обзор SWL](README.ru.md) · [Заголовок SWL](include/swl.h) · [Заголовок SWC](include/swl_swc.h) · [Реализация сцен](src/scene.c) · [Реализация SWC](src/swc_link.c)

Новые функции SWL 0.3.35 дополняют [однокадровую упаковку](swl_link_abc_movie_ex.ru.md).
Старые функции и структуры не меняют ABI и поведение: SWLP1 автоматически
выбирает SWF9, либо SWF10 при записи winding, FWS/CWS.

| Вход | Функция с точным target |
| --- | --- |
| Заимствованный план и блоки ABC | `swl_link_abc_scene_ex` |
| Полный проект и библиотеки SWC | `swl_link_swc_project_ex` |
| Проект с отбором достижимых ABC | `swl_link_swc_reachable_ex` |

```c
int result = swl_link_abc_scene_ex(plan, size, blocks, count, document_class,
    13, SWL_ABC_ZWS, writer, user, error, capacity);
```

Аргументы `plan/size`, `blocks/count`, `document_class`, `writer/user`,
`error/capacity` описаны в [старом договоре](swl_link_abc_scene.ru.md).
Для SWC вместо плана и блоков передаются `options` и существующий
`SwlAbcProject`, как в [связывании SWC](swl_link_swc_project.ru.md).
Добавлены два аргумента: версия 9–43 и формат `SWL_ABC_FWS`,
`SWL_ABC_CWS` либо `SWL_ABC_ZWS` (только SWF13–43 с кодировщиком).
Нулевая версия недопустима. Если запись W требует SWF10, SWF9
отвергается до вызова writer; не повышается молча. При успехе
writer получает ровно один готовый фильм; при отклонении входа или
ошибке кодирования — ни одного. Возврат 1/0 означает успех/ошибку.
Новые входы не открывают файлы; сохраняют заимствование и правила
перенумерации/отбора символов. Линкер не проверяет версионный каталог
классов и членов AS3; исходные SWC пока ограничены профилем Player 9.

## Пример

Соберите ABC из [ZwsMovie.as](../flashVM/examples/actionscript/swf13_zws/ZwsMovie.as).
План [ZwsMovie.swlp](../flashVM/examples/actionscript/swf13_zws/ZwsMovie.swlp)
содержит две именованные сцены, W-контур и размещение на втором кадре:

```sh
swl abc scene.swf ZwsMovie.abc --scene ZwsMovie.swlp --document-class ZwsMovie --swf-version 13 --zws
```

Опустите `--zws` для CWS или замените на `--uncompressed` для FWS.
Результаты сборки оставляйте в build/ или временной папке, не в Git.
Тесты сравнивают тела FWS/CWS и независимо декодируют ZWS, проверяют
отказ SWF9 для W и отсутствие вызова writer, отбор ABC и перенос ID SWC.
