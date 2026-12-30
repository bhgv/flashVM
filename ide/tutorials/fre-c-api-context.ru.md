# API FRE · Контексты и владение

[English](fre-c-api-context.md) · [Курс](fre-c-start.ru.md)

![Создаём расширение и контекст у владельца, освобождаем в обратном порядке](images/fre-c-api-context.svg)

Компонуйте с `flashvm`. Синхронные операции выполняются в потоке владельца VM. `FVM_Context` обозначает владельца VM. `FVM_FREContext *` представляет экземпляр со стороны хоста. `FREContext` служит непрозрачным токеном в обработчиках расширения. Эти типы нельзя подменять друг другом.

## API хоста

```c
#include "flashvm/fre.h"

FVM_Result fvm_fre_extension_open(FVM_Context *owner, FREInitializer initializer,
    FREFinalizer finalizer, FVM_FREExtension **out);
FVM_Result fvm_fre_context_create(FVM_FREExtension *extension,
    const char *type, FVM_FREContext **out);
FVM_Result fvm_fre_context_function(FVM_FREContext *context,
    const char *name, size_t length, FVM_Object **out);
FVM_Result fvm_fre_context_dispose(FVM_FREContext *context);
FVM_Result fvm_fre_extension_close(FVM_FREExtension *extension);
```

**[Открытие](../../flashVM/doc/FVM_FRE_EXTENSION_OPEN.ru.md)** принимает владельца VM и доверенный инициализатор. От инициализатора хост получает общие данные расширения, обязательный инициализатор контекста и необязательный финализатор контекста. Отдельный параметр `finalizer` отвечает за освобождение общих данных при закрытии. При успехе через `out` хост получает расширение во владение.

**[Создание](../../flashVM/doc/FVM_FRE_CONTEXT_CREATE.ru.md)** принимает тип в UTF-8 длиной до 1024 байтов до нуля. NULL и пустая строка различаются. В таблице допускается от 0 до 4096 записей. У каждой должно быть уникальное непустое имя в UTF-8 до 1024 байтов с завершающим нулём и действующий адрес функции. Ошибка таблицы даёт `FVM_UNSUPPORTED`. Если создание прервалось после входа в инициализатор контекста, будет вызван заданный финализатор контекста. Он должен учитывать частичную инициализацию.

**[Поиск Function](../../flashVM/doc/FVM_FRE_CONTEXT_FUNCTION.ru.md)** сравнивает `length` байтов без нуля с учётом регистра. При первом поиске адаптер закрепляет частную Function. Повторный поиск в том же экземпляре возвращает ссылку на тот же объект. Отсутствие имени даёт `FVM_NOT_FOUND`. Для `"add"` передайте длину 3. Поиск не запускает метод.

**[Освобождение](../../flashVM/doc/FVM_FRE_CONTEXT_DISPOSE.ru.md)** отзывает функции и завершает экземпляр. Для **[закрытия](../../flashVM/doc/FVM_FRE_EXTENSION_CLOSE.ru.md)** сначала освободите все экземпляры. При занятости возвращается `FVM_INVALID_ARGUMENT`, запись сохраняется. Исключение финализатора даёт `FVM_ERROR` и уничтожает запись, как при успехе. Повторно использовать такой дескриптор нельзя. Уничтожение VM отсоединяет записи хоста. Потоку владельца всё равно нужно освободить контексты и закрыть расширение, хотя указатели на объекты VM уже недействительны.

При успехе хост получает `FVM_OK`. Под выходные параметры передавайте отдельные доступные для записи переменные. При отказе они сохраняют прежнее значение. Ошибка выделения памяти может дать `FVM_OUT_OF_MEMORY`. См. [полную последовательность вызовов](fre-c-dispose.ru.md).

## API обработчика

```c
#include "flashvm/fre.h"

FREResult FREGetContextNativeData(FREContext context, void **out);
FREResult FRESetContextNativeData(FREContext context, void *data);
FREResult FREGetContextActionScriptData(FREContext context, FREObject *out);
FREResult FRESetContextActionScriptData(FREContext context, FREObject value);
```

Используйте текущий токен в инициализаторе контекста, методе или финализаторе контекста. Изначально оба слота пусты. Передача NULL при записи очищает соответствующий слот. Неверный контекст или указатель выхода даёт `FRE_INVALID_ARGUMENT`. Вне активного контекста получите `FRE_WRONG_THREAD`.

Операция [записи нативных данных](../../flashVM/doc/FRESETCONTEXTNATIVEDATA.ru.md) сохраняет один указатель. При [чтении](../../flashVM/doc/FREGETCONTEXTNATIVEDATA.ru.md) он заимствуется. Освобождение ресурса обеспечьте явно. У общего указателя `functionData` может быть другой владелец.

Операция [записи данных ActionScript](../../flashVM/doc/FRESETCONTEXTACTIONSCRIPTDATA.ru.md) копирует одно примитивное значение. При отказе сохранится прежнее значение. [Чтение](../../flashVM/doc/FREGETCONTEXTACTIONSCRIPTDATA.ru.md) создаёт новый дескриптор текущего вызова или возвращает NULL для null. Новый дескриптор расходует лимит текущего вызова. Проверяйте `FRE_OK` при каждом обращении. Благодаря этому слоту [счётчик](fre-c-counter.ru.md) обходится без нативных выделений.

[Назад](fre-c-dispose.ru.md) · [Дальше](fre-c-api-values.ru.md)
