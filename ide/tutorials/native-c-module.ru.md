# C 5. Сборка загружаемого модуля

[English](native-c-module.md)

Расчёт работает. Теперь хотим заменять библиотеку без пересборки SWF и без устаревшего адреса C в кнопке. Здесь проходит граница между встроенным стековым API и загрузчиком локальных модулей. Сохраним арифметику и явно сменим соглашение о вызове.

![Модуль публикует описание scale. Хост передаёт v3, внутри которой находятся v2 и v1.](images/native-c-module.svg)

## 1. Описываем экспорт

Создайте `native-lab/module.c`. Компилируйте как C для той же архитектуры и с теми же заголовками, что и хост. В описании экспорта требуется FVM_NativeFunction. Приводить к этому типу указатель на стековый обработчик нельзя. Аргументы теперь начинаются с `args[0]`. При успехе записываем значение через `out` и возвращаем FVM_OK.

```c
/* Copyright (c) 2026 bhgv
 * EN: Trusted scale module. RU: Доверенный модуль scale.
 */
#include "flashvm/native_module.h"


/* EN: Read two values, write out via the host table in data.
 * RU: Прочитать два значения, записать out через таблицу хоста в data. */
static FVM_Result scale(FVM_Context *vm, FVM_Object *receiver,
    unsigned argc, const FVM_Value *args, FVM_Value *out, void *data)
{
    const FVM_NativeModuleCallV1 *call = (const FVM_NativeModuleCallV1 *)data;
    (void)vm;
    (void)receiver;
    if (!call || !call->api || argc != 2 || !args || !out ||
        args[0].type != FVM_VALUE_NUMBER || args[1].type != FVM_VALUE_NUMBER)
    {
        return FVM_INVALID_ARGUMENT;
    }
    call->api->v2.v1.value_number(out, args[0].number * args[1].number);
    return FVM_OK;
}


static const FVM_NativeModuleExportV1 exports[] = {
    {"scale", sizeof("scale") - 1, scale}
};

FVM_NATIVE_MODULE_PUBLIC const FVM_NativeModuleDescriptorV1
flashvm_native_module_v1 = {
    sizeof(FVM_NativeModuleDescriptorV1),
    FVM_NATIVE_MODULE_VERSION_1, FVM_ABI_VERSION,
    FVM_NATIVE_API_VERSION_3, sizeof(exports) / sizeof(exports[0]), exports
};
```

Загрузчик передаёт в `data` адрес записи с таблицей хоста и необязательным указателем приложения в `call->userdata`. Нам нужна только таблица. Для умножения не понадобятся контекст и объект-получатель. Проверка числа аргументов до обращения к массиву защитит от чтения за границей.

Функция `value_number` находится в первой версии таблицы. Внутри v3 до неё ведут поля `v2.v1`. Библиотека обходится без прямых ссылок на символы ВМ. Неизменяемый массив экспортов сопоставляет имя с длиной и обработчик. Единственный открытый символ данных должен называться ровно `flashvm_native_module_v1`. Дескриптор задаёт размер структуры, её версию, ABI ядра, запрошенную версию таблицы, число экспортов и сам массив.

## 2. Собираем библиотеку в Linux

Откройте терминал в корне репозитория. Сохраните каталог сборки из первого урока. Первая команда создаёт разделяемую библиотеку с позиционно-независимым кодом. Вторая показывает определённые в ней динамические символы.

```sh
cc -std=c89 -fPIC -shared -IflashVM/include \
  native-lab/module.c -o native-lab/build/scale.so
nm -D --defined-only native-lab/build/scale.so
```

**Проверка.** Найдите `flashvm_native_module_v1`. Сам обработчик объявлен как static. Если дескриптор не виден, проверьте написание имени и доступность символа при экспорте. Наличие символа ещё ничего не говорит о содержимом. В следующем уроке загрузчик проверит дескриптор, а хост проверит результат расчёта.

**Доверие к коду.** Загружайте только свои проверенные библиотеки и зависимости. Инициализация библиотеки может начаться в момент открытия файла операционной системой, ещё до проверки дескриптора. Никогда не передавайте путь прямо из SWF. Для пакета AIR с идентификатором расширения и именованными функциями откройте [курс FRE](fre-c-start.ru.md).

[Назад · Таблица](native-c-abi.ru.md) · [Дальше · Закрытие](native-c-lifetime.ru.md) · [API · Открытие](native-c-api-module.ru.md) · [Объявления](../../flashVM/include/flashvm/native_module.h) · [Вложенные таблицы](../../flashVM/include/flashvm/native_lease.h) · [Модуль кнопки](../../flashVM/examples/embedding/lease_button/module.c)
