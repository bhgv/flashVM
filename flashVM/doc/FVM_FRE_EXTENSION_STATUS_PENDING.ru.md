# fvm_fre_extension_status_pending

[English](FVM_FRE_EXTENSION_STATUS_PENDING.md) · [Регистрация сигнала](FVM_FRE_EXTENSION_STATUS_NOTIFY.ru.md) · [Адаптер FRE](FRE_ADAPTER.ru.md)

Получить общее число ожидающих статусов всех живых экземпляров
зарегистрированного расширения, включая ручные и созданные AS3.

```c
#include "flashvm/fre.h"
FVM_Result fvm_fre_extension_status_pending(FVM_FREExtension *extension, size_t *pending);
```

Линковать с flashvm. В свободном потоке владельца передать открытое,
подключённое `extension` и записываемый `pending`. [FVM_OK](../include/flashvm/flashvm.h#L44) записывает число
сообщений (0 для пустой очереди). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) не меняет результат:
при нулевых аргументах, занятом или отсоединённом расширении, вызове при
сборке мусора или в нативном обработчике. События не извлекаются и не
доставляются, память не выделяется. Число читается за постоянное время
под мьютексом реестра. После возврата новый отправитель может изменить
его, поэтому для ожидания нужен сигнал и защита от его пропуска, а не
периодический опрос.

Каждый принятый статус увеличивает счётчик до сигнала; извлечение,
доставка (даже при исключении слушателя), откат создания и удаление
экземпляра вычитают прочитанные или отброшенные записи. Порядок FIFO и
прежние ограничения отдельных экземпляров сохраняются.

```c
size_t queued = 0;
FVM_Result status = fvm_fre_extension_status_pending(extension, &queued);
if (status == FVM_OK && queued != 0)
{
    /* Обработать нужный экземпляр у владельца, затем перепроверить. */
}
```

[Объявление](../include/flashvm/fre.h) · [Реализация](../src/capi/fre_status.cpp)
· [Регрессия](../tests/fre_status.cpp) · [Экземпляры AS3](../tests/fre_air.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_fre_extension_status_pending` | function | [include/flashvm/fre.h:203](../include/flashvm/fre.h#L203) |
| `FVM_FREExtension` | struct | [src/capi/fre_context_private.hpp:16](../src/capi/fre_context_private.hpp#L16) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
<!-- source-links:end -->
