# fvm_native_module_function

[English](FVM_NATIVE_MODULE_FUNCTION.md) · [Передача функций локальных модулей и DisVM без глобальных имён](AIR_RUNTIME.ru.md#native-private)

```c
#include "flashvm/native_module.h"
#include "flashvm/function.h"

FVM_Result fvm_native_module_function(FVM_NativeModule *module, size_t export_index,
    FVM_Object *capture, FVM_Object **function);
```

Подключите flashvm. Вызывайте только в потоке владельца вне сборки мусора и уничтожения контекста. Флагов и значений по умолчанию нет.

Возвращает закрытую от глобального поиска функцию открытого доверенного модуля.
Индекс export_index отсчитывается от нуля и меньше [fvm_native_module_export_count](../include/flashvm/native_module.h#L148).
Необязательный capture принадлежит владельцу модуля. Передайте доступную для
записи ячейку function. Закрепите результат до GC. Глобальные имена сохраняют
значения. Модуль учитывает эту привязку вместе с именованными до
[fvm_native_module_close](../include/flashvm/native_module.h#L252). Отдельный номер хосту не выдаётся.

[FVM_OK](../include/flashvm/flashvm.h#L44) создаёт независимую функцию. [FVM_INVALID_ARGUMENT](../include/flashvm/flashvm.h#L47) означает отсутствие,
отсоединение или занятость модуля, неверный экспорт, чужой capture либо отсутствие
выхода. [FVM_OUT_OF_MEMORY](../include/flashvm/flashvm.h#L46) означает нехватку памяти для реестра или привязки.
При ошибке выход сохраняется. Закрытие занятого модуля отклоняется целиком.
После закрытия сохранённая функция возвращает [FVM_NOT_FOUND](../include/flashvm/flashvm.h#L49). Храните данные
хоста до закрытия. Требуется локальный загрузчик. Проверено на Linux x64.

[Одна кнопка AS3 со сменными обработчиками C и DisVM](../examples/embedding/lease_button/README.ru.md).

## Пример

Для тестового модуля с настроенным State экспорт 1 прибавляет 40. Сразу вызовите его в ctx, проверьте value (42) и закройте module снаружи при любом исходе.

```c
FVM_Object *fn;
FVM_Value arg, value;
FVM_Result status = fvm_native_module_function(module, 1, NULL, &fn);
if (status != FVM_OK)
{
    return status;
}
fvm_value_number(&arg, 2);
return fvm_function_invoke(ctx, fn, NULL, 1, &arg, &value);
```

[Реализация](../src/capi/native_module.cpp) · [Запускаемый тест](../tests/native_module/avm2.cpp)

<!-- source-links:start -->
## Исходники / Source declarations

Ссылки ведут к объявлениям/определениям в текущем дереве исходников;
номера строк обновляются скриптом `scripts/link_documentation_sources.py`.
Source line links describe the current checkout, including in historical notes.

| Символ / Symbol | Вид / Kind | Исходник / Source |
| --- | --- | --- |
| `fvm_function_invoke` | function | [include/flashvm/function.h:79](../include/flashvm/function.h#L79) |
| `FVM_INVALID_ARGUMENT` | enum constant | [include/flashvm/flashvm.h:47](../include/flashvm/flashvm.h#L47) |
| `fvm_native_module_close` | function | [include/flashvm/native_module.h:252](../include/flashvm/native_module.h#L252) |
| `fvm_native_module_export_count` | function | [include/flashvm/native_module.h:148](../include/flashvm/native_module.h#L148) |
| `fvm_native_module_function` | function | [include/flashvm/native_module.h:175](../include/flashvm/native_module.h#L175) |
| `FVM_NativeModule` | struct | [src/capi/native_module.cpp:26](../src/capi/native_module.cpp#L26) |
| `FVM_NOT_FOUND` | enum constant | [include/flashvm/flashvm.h:49](../include/flashvm/flashvm.h#L49) |
| `FVM_Object` | struct | [src/core/runtime.hpp:235](../src/core/runtime.hpp#L235) |
| `FVM_OK` | enum constant | [include/flashvm/flashvm.h:44](../include/flashvm/flashvm.h#L44) |
| `FVM_OUT_OF_MEMORY` | enum constant | [include/flashvm/flashvm.h:46](../include/flashvm/flashvm.h#L46) |
| `FVM_Result` | enum | [include/flashvm/flashvm.h:42](../include/flashvm/flashvm.h#L42) |
| `FVM_Value` | struct | [include/flashvm/value.h:26](../include/flashvm/value.h#L26) |
| `fvm_value_number` | function | [include/flashvm/value.h:50](../include/flashvm/value.h#L50) |
<!-- source-links:end -->
