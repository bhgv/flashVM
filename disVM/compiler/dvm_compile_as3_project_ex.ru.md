# dvm_compile_as3_project_ex / dvm_compile_as3_project_sources_ex

[English](dvm_compile_as3_project_ex.md) · [Обзор](README.ru.md) · [C API](compiler_engine.h) · [Реализация](abc_project.c) · [Линкер](../../linker/swl_link_abc_scene_ex.ru.md)

Сервис C99 версии 0.1.2 принимает точную версию выходного SWF для
[существующего проекта](dvm_compile_as3_project.ru.md), включая SWLP1,
SWC и найденные через resolver снимки исходников. Старые API и ABI
не меняются: прежний профиль CWS/SWF9 либо SWF10 для W сохраняется.
Вызовы передают нативному линкеру точную версию, не меняют заголовок после сборки.

| Аргумент | Назначение |
| --- | --- |
| sources/count, optimize/debug | Те же снимки, оптимизация и индекс отладчика. |
| swf_version | 9, 10, 11, 12 или 13. Ноль недопустим. |
| encoding | DVM_AS3_FWS, DVM_AS3_CWS, DVM_AS3_ZWS (только SWF13 с кодировщиком). |
| resolve/user | В sources_ex: прежний договор поставщика исходников. |
| output | Собственные байты фильма/индекса, освобождаются dvm_compile_dispose. |

```c
if (dvm_as3_target_available(13, DVM_AS3_ZWS))
{
    dvm_compile_as3_project_ex(sources, count, 1, 1, 13,
        DVM_AS3_ZWS, &output);
    /* Check stage and consume bytes. / Проверить stage и использовать байты. */
    dvm_compile_dispose(&output);
}
```

Запрос возможности не вызывает парсер/VM. Неверный target/encoding
даёт DVM_COMPILE_INVALID; допустимый ZWS без SDK — DVM_COMPILE_BACKEND,
оба до поиска зависимостей. План с W на SWF9 даёт локализованную
DVM_COMPILE_SOURCE в .swlp. Ошибка не отдаёт частично сформированных
буферов. Прежняя сериализация вызовов Coco/R, бюджет и снимки отладки
сохранены. Это выбор версии контейнера, **не** проверка каталога
нативных классов/членов или всех изменений Player. Limbo/IDE продолжает
использовать прежний профиль до подключения нового входа.

[Пример проекта и запуск](examples/as3-target/README.ru.md).
