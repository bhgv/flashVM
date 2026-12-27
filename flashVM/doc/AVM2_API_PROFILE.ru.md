# Профили имён API AVM2 (R02/R09)

[English](AVM2_API_PROFILE.md) · [Роадмап](SWF13_3D_ROADMAP.ru.md) ·
[Урок C](../examples/embedding/avm2_api_profile/README.ru.md) ·
[Урок AS3](../examples/actionscript/swf10_api_profile/README.ru.md)

Player 10.0 и 10.1 используют SWF 10. Версия исходного контейнера и
запрошенный профиль нативных имён хранятся отдельно в каждом
проверенном плане AVM2, включая независимые фильмы и копии рабочих VM.
Выбор хранится в непрозрачном контексте без изменения ABI 4 и [FVM_Config](../include/flashvm/flashvm.h#L55).

## Интерфейс C

Подключите [flashvm/avm2_api_profile.h](../include/flashvm/avm2_api_profile.h).

| Выбор | Эффективный каталог для SWF 9 | Для SWF 10 |
| --- | --- | --- |
| [`FVM_AVM2_API_AUTO`](../include/flashvm/avm2_api_profile.h#L16) (0) | 9 | 10.0 |
| [`FVM_AVM2_API_FP9`](../include/flashvm/avm2_api_profile.h#L17) (900) | 9 | 9 |
| [`FVM_AVM2_API_FP10_0`](../include/flashvm/avm2_api_profile.h#L18) (1000) | 9 | 10.0 |
| [`FVM_AVM2_API_FP10_1`](../include/flashvm/avm2_api_profile.h#L19) (1001) | 9 | выбор 10.1 |

Последняя строка выбирает отдельный профиль 10.1: к каталогу 10.0
добавлены [TouchEvent](AVM2_TOUCH_EVENT.ru.md) и
[Multitouch / MultitouchInputMode](AVM2_MULTITOUCH.ru.md), а также
[классы событий жестов](AVM2_GESTURE_EVENTS.ru.md). Полный каталог 10.1 ещё
не реализован. AUTO намеренно сохраняет прежнее поведение.

- `fvm_context_set_avm2_api_profile(context, profile)`: вызывать в потоке
  владельца до появления канонического фильма, живого домена AVM2,
  активной задачи или импорта. Возвращает [FVM_OK](../include/flashvm/flashvm.h#L44) либо [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47).
  При ошибке прежний выбор сохранён.
- `fvm_context_get_avm2_api_profile(context, &profile)`: прочитать
  запрошенный выбор, а не эффективный уровень конкретного фильма.
  При нулевых аргументах ошибка без записи результата.

```c
FVM_AVM2ApiProfile profile;
FVM_Result status = fvm_context_set_avm2_api_profile(context, FVM_AVM2_API_FP10_1);
if (status == FVM_OK)
{
    status = fvm_context_get_avm2_api_profile(context, &profile);
}
```

Единый фильтр используется до связывания статических имён ABC и при
разрешении динамических определений, включая getDefinitionByName и
ApplicationDomain.hasDefinition. Прежний допуск обобщённых имён Vector
применяется и при выборе каталога 9. Интерпретатор и JIT используют
один проверенный план и диспетчер C++98. При переносе копируется профиль
каждого плана; рабочая VM наследует выбор владельца для последующих
фильмов. У независимых контекстов свой выбор.

## Ограничения

Это допуск имён классов, обобщённых типов и селекторов, а не полная
историческая эмуляция API. Полные каталоги 10.0/10.1, версионность
членов и опкодов, будущие SWF и внешние межверсионные библиотеки
остаются открытыми. Допуск тегов SWF и AVM1 не меняется. Новые проверки
файловых, сетевых и браузерных разрешений не вводятся; за доступ и
возможности отвечает хост/Dis VFS. Статическое имя вне каталога
отклоняется с [FVM_UNSUPPORTED](../include/flashvm/flashvm.h#L48) до исполнения. При отсутствии динамического
имени сохранено прежнее поведение поиска.

## Проверка

ASC-раннер собирает статический пример SampleDataEvent и рефлективный
пример с поиском по строке с оптимизацией и без неё. Один ABC
упаковывается в SWF 9 и SWF 10 и проверяется во всех четырёх профилях
в обоих движках. Тесты смешанных планов и рабочих потоков проверяют
сохранение профиля после GC и требуют нативных входов без fallback при
наличии JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_AVM2_API_AUTO` | enum constant | [include/flashvm/avm2_api_profile.h:16](../include/flashvm/avm2_api_profile.h#L16) |
| `FVM_AVM2_API_FP10_0` | enum constant | [include/flashvm/avm2_api_profile.h:18](../include/flashvm/avm2_api_profile.h#L18) |
| `FVM_AVM2_API_FP10_1` | enum constant | [include/flashvm/avm2_api_profile.h:19](../include/flashvm/avm2_api_profile.h#L19) |
| `FVM_AVM2_API_FP9` | enum constant | [include/flashvm/avm2_api_profile.h:17](../include/flashvm/avm2_api_profile.h#L17) |
| `FVM_AVM2ApiProfile` | enum | [include/flashvm/avm2_api_profile.h:14](../include/flashvm/avm2_api_profile.h#L14) |
| `FVM_Config` | struct | [include/flashvm/flashvm.h:55](../include/flashvm/flashvm.h#L55) |
| `fvm_context_get_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:36](../include/flashvm/avm2_api_profile.h#L36) |
| `fvm_context_set_avm2_api_profile` | function | [include/flashvm/avm2_api_profile.h:30](../include/flashvm/avm2_api_profile.h#L30) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_UNSUPPORTED` | enum constant | [include/flashvm/flashvm.h:48](../include/flashvm/flashvm.h#L48) |
<!-- source-links:end -->
