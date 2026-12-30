# C 3. Запись свойства объекта

[English](native-c-table.md)

Примем 6 и 7 за стороны прямоугольника. В будущем инспектор сможет читать несколько измерений по именам. Создадим первое поле `area` и тут же прочитаем его в обработчике. Пока будем возвращать число, чтобы прежний хост проверял весь путь от записи до чтения.

![В объект T записываем 42 под именем area. Чтение кладёт 42 обратно на стек.](images/native-c-table.svg)

## 1. Замените scale в main.c

Оставьте `install`, `rejects_text` и `main`. Слово `newtable` обозначает стековую операцию. Она создаёт обычный объект FlashVM со свойствами.

```c
/* [GC:] EN: Store the product on a stack-rooted object, then read it.
 * RU: Записать произведение в объект на стеке и прочитать его. */
static int scale(FVM_Stack *s)
{
    double x;
    double factor;
    FVM_Result rc;
    if (fvm_stack_size(s) != 2)
    {
        return FVM_INVALID_ARGUMENT;
    }
    rc = fvm_stack_checknumber(s, 1, &x);
    if (rc == FVM_OK)
    {
        rc = fvm_stack_checknumber(s, -1, &factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_newtable(s);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_pushnumber(s, x * factor);
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_setfield(s, -2, "area");
    }
    if (rc == FVM_OK)
    {
        rc = fvm_stack_getfield(s, -1, "area");
    }
    return rc == FVM_OK ? 1 : rc;
}
```

## 2. Проследите за стеком

Читайте строки схемы слева направо. T обозначает объект. Сразу после `newtable` он третий. Добавляем 42 и T оказывается на одну позицию ниже вершины. Для записи берём индекс −2. При успешной записи 42 снимается, а T опять на вершине. Чтение `area` у объекта по индексу −1 снова добавляет число. Возвращаем 1 и выбираем только это число. Освобождать временный объект вручную не нужно.

Выполните `cmake --build . --target native-lesson` и `./native-lesson` в `native-lab/build`. Ожидается 42. Вызов со строкой прервётся до выделения памяти под объект.

**Найдите ошибку индекса.** Временно замените индекс при записи на −1. В этот момент на вершине число. Запись вернёт FVM_INVALID_ARGUMENT и оставит вершину на месте. Код пропустит чтение и передаст ошибку хосту. Верните −2 и проверьте успешный вызов.

**Выберите время жизни.** Чтобы вернуть сам объект, уберите чтение и переделайте хост под FVM_VALUE_OBJECT. Сборщик не видит указатель, сохранённый в C после вызова. Оставьте ссылку в ВМ или закрепите объект до сборки мусора, а по окончании снимите закрепление. В уроке 6 сделаем это для Function.

[Назад · Ошибки](native-c-stack.ru.md) · [Дальше · ABI](native-c-abi.ru.md) · [API · setfield](native-c-api-values.ru.md) · [Корни GC](../../flashVM/doc/GC_NATIVE_ROOTS.ru.md) · [Заголовок](../../flashVM/include/flashvm/auxlib.h) · [Реализация](../../flashVM/src/capi/stack_c.cpp)
