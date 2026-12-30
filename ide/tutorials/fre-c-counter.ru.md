# 3. Пишем add на C

[English](fre-c-counter.md) · [Курс](fre-c-start.ru.md) · [API](fre-c-api-context.ru.md)

![Семь плюс пять даёт двенадцать. При переполнении остаётся прежняя сумма](images/fre-c-counter.svg)

Рядом с каталогом репозитория создайте каталог `meter`, а в нём файл `meter.c`. Скопируйте туда этот блок. В конец того же файла добавляйте блоки C из уроков 4–6 по порядку. В последнем уроке будет файл сборки. [Заголовки](../../flashVM/include/flashvm/fre.h) уже входят в FlashVM.

## Договоримся о результате

Начинаем с нуля. Метод принимает одно знаковое приращение в пределах 32 бит. Он возвращает новую сумму как Number. При неверном аргументе или выходе за диапазон метод возвращает null ActionScript и оставляет прежнюю сумму.

```c
#include "flashvm/fre.h"
#include "flashvm/function.h"
#include "flashvm/gc.h"
#include <stdio.h>
#include <string.h>

/* EN: Add one signed increment to this context. Return AS null on error.
 * RU: Прибавить знаковое приращение к счётчику. Ошибка даёт null AS. */
static FREObject add(FREContext ctx, void *data,
    uint32_t argc, FREObject argv[])
{
    FREObject prior, next;
    int32_t delta, total = 0;
    (void)data;
    if (argc != 1 || FREGetObjectAsInt32(argv[0], &delta) != FRE_OK)
    {
        return NULL;
    }
    if (FREGetContextActionScriptData(ctx, &prior) != FRE_OK ||
        (prior && FREGetObjectAsInt32(prior, &total) != FRE_OK))
    {
        return NULL;
    }
    if (FRENewObjectFromDouble((double)total + delta, &next) != FRE_OK ||
        FREGetObjectAsInt32(next, &total) != FRE_OK ||
        FRESetContextActionScriptData(ctx, next) != FRE_OK)
    {
        return NULL;
    }
    return next;
}
```

## Разберём вызов add(5)

У `FREFunction` параметр ctx указывает, с каким счётчиком работаем. Отдельный указатель `data` относится к регистрации метода. До обращения к `argv` проверяем `argc`. [FREGetObjectAsInt32](../../flashVM/doc/FREGETOBJECTASINT32.ru.md) извлекает 5 из первого аргумента. Он также принимает Boolean как 0 или 1. Чтобы разрешить только Number, сначала проверьте `FREGetObjectType`.

Если в [слоте ActionScript](../../flashVM/doc/FREGETCONTEXTACTIONSCRIPTDATA.ru.md) хранится 7, в `prior` появится новый дескриптор семёрки. Для пустого слота получим NULL, и локальная сумма останется нулевой. Дескриптор действует только в этом вызове.

При сложении двух знаковых чисел на C возможен выход за 32 бита. Переводим первое слагаемое в double до сложения. В таком формате FlashVM представляет эту сумму точно. Повторное чтение целого проверяет диапазон перед [сохранением](../../flashVM/doc/FRESETCONTEXTACTIONSCRIPTDATA.ru.md). После возврата сохранится копия значения, а дескриптор утратит силу.

## Предскажите результат

На новом счётчике попробуйте 2147483647, затем 1 и −2. Ожидаются 2147483647, null, 2147483645. Дробное приращение 0.5 тоже даст null. В [справочнике значений](fre-c-api-values.ru.md) разобрана разница между ответом метода и отказом хоста в вызове.

[Назад](fre-c-package.ru.md) · [Дальше](fre-c-state.ru.md)
