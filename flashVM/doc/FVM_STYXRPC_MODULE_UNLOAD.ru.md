# fvm_styxrpc_module_unload

**0.3101 · Экспорт функций.** Когда включена [передача функций](REMOTE_FUNCTIONS.ru.md), в брокере могут оказаться несколько поколений одного имени или методы разных экземпляров модуля. При успешном одиночном или групповом отзыве, закрытии расширения или [выгрузке модуля DisVM](FVM_STYXRPC_MODULE_UNLOAD.ru.md) брокер за один проход снимает соответствующие закрепления. При отказе группы все её цели остаются доступны. Хост может по-прежнему удерживать старую локальную функцию. Вызов и повторный экспорт отозванной функции возвращают [`FVM_NOT_FOUND`](../include/flashvm/flashvm.h#L49). Если явно отозвать только адрес в брокере, действующую функцию можно экспортировать снова. Перед выгрузкой верните кучу хосту и сохраняйте сеанс до возврата из вызова.

[English](FVM_STYXRPC_MODULE_UNLOAD.md) · [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private)

```c
#include "flashvm/styxrpc_module.h"
#include "flashvm/function.h"

FVM_Result fvm_styxrpc_module_unload(FVM_Context *context, FVM_Object *proxy);
```

Подключите flashvm_styxrpc (FVM_ENABLE_STYXRPC=ON). Вызывайте только в потоке владельца вне сборки мусора и уничтожения контекста. Флагов и значений по умолчанию нет.

Закрывает указанный типизированный прокси в контексте владельца. Для последующих
обращений удерживайте прокси корнем. Та же операция доступна как os.unload.
До освобождения каталога отзываются все оставшиеся номера методов именно этого
прокси. Другие прокси того же пути и независимо удерживаемые каналы результатов
сохраняют свой срок жизни. Перезагрузки, повтора или закрытия сессии не происходит.

[FVM_OK](../include/flashvm/flashvm.h#L44) означает закрытие. [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49) означает повторное закрытие (скриптовая
обёртка вернёт false). [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) отклоняет неверный или чужой объект,
недоступного владельца или выполняющийся вызов по привязке без изменения группы.
Повторите закрытие после выхода из обработчика. Уже начатый обычный вызов прокси
откладывает освобождение каталога до возврата. Очистка может ждать Styx clunk.
Для остановленного рабочего потока очистка отложена. Код описывает только местное
закрытие. Храните сессию до завершения работы последнего пользователя.

## Пример

Для закреплённого прокси в ctx эта очистка принимает повторное закрытие за успех и передаёт ошибку занятости.

```c
FVM_Result status = fvm_styxrpc_module_unload(ctx, proxy);
if (status == FVM_NOT_FOUND)
{
    return FVM_OK;
}
return status;
```

[Реализация](../src/styxrpc/module_import.c) · [Запускаемый тест](../tests/styxrpc/module-lease.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `FVM_Context` | struct | [src/core/runtime.hpp:382](../src/core/runtime.hpp#L382) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `fvm_styxrpc_module_unload` | function | [include/flashvm/styxrpc_module.h:100](../include/flashvm/styxrpc_module.h#L100) |
<!-- source-links:end -->
