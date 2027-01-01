# fvm_fre_context_dispatcher

**0.3100 · Срок действия экспорта.** Хост может передать [диспетчер](FVM_FRE_CONTEXT_DISPATCHER.ru.md) или [именованную функцию](FVM_FRE_CONTEXT_FUNCTION.ru.md) через [брокер функций](REMOTE_FUNCTIONS.ru.md). Передавайте только необходимые полномочия. Диспетчер открывает доступ ко всей таблице. Обработчик работает в потоке брокера с исходной кучей. Токены FRE и указатели хоста остаются на источнике. Перед чтением очереди событий или [закрытием контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md) верните кучу вызовом `fvm_context_function_serve(owner, 0)`. Закрытие контекста снимает его корни в брокере. Пока брокер доступен, вызовы старых прокси возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). После остановки брокера возможна ошибка транспорта.

[English](FVM_FRE_CONTEXT_DISPATCHER.md) · [FRE](FRE_ADAPTER.ru.md) · [fre.h](../include/flashvm/fre.h) · [fre_call_binding.inc](../src/capi/fre_call_binding.inc)

~~~c
#include "flashvm/fre.h"
FVM_Result fvm_fre_context_dispatcher(FVM_FREContext *context, FVM_Object **out);
~~~

Полученная Function принимает первым аргументом непустую строку UTF-8 длиной до 1024 байтов без внутренних нулей. Затем идут обычные аргументы FRE. Например, dispatch("change", 2) передаёт один аргумент 2. Сравнение точное с учётом регистра. Некорректное имя даёт [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47), неизвестное имя даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Вход в подходящий обработчик и передача результата совпадают с [отдельной функцией](FVM_FRE_CONTEXT_FUNCTION.ru.md). Для подписки на события используйте [объект](FVM_FRE_CONTEXT_OBJECT.ru.md).

Слинкуйте хост C89 с flashvm. Передайте живой context и отдельный выход out в потоке владельца вне сборки мусора и чужих вызовов. [FVM_OK](../include/flashvm/flashvm.h#L44) возвращает один и тот же заимствованный объект на каждый запрос. Разные контексты имеют разные объекты. Сборщик удерживает объект до [удаления контекста](FVM_FRE_CONTEXT_DISPOSE.ru.md). Сохранившийся у гостя вызов после отзыва даёт [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Хост отвечает за создание и удаление. Отдавайте этот объект только гостю, которому разрешена вся таблица функций.

При ошибке out сохраняется. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает неверный указатель, занятый либо отсоединённый контекст. Нехватка памяти даёт [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46). Ошибки создания и закрепления регистрации передаются вызывающему. Покрытие включает [вызовы](../tests/fre_context.cpp) и [события](../tests/fre_status_avm2.cpp) для SWF 9 и AIR SWF 51 в интерпретаторе и JIT.

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_context_function_serve` | function | [include/flashvm/capability.h:80](../include/flashvm/capability.h#L80) |
| `fvm_fre_context_dispatcher` | function | [include/flashvm/fre.h:208](../include/flashvm/fre.h#L208) |
| `FVM_FREContext` | struct | [src/capi/fre_context_private.hpp:52](../src/capi/fre_context_private.hpp#L52) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
