# 1. От AIR к обработчику на C

[English](fre-c-start.md) · [API](fre-c-api-context.ru.md)

![Пути вызова одной операции на C из AIR и из хоста FlashVM](images/fre-c-start.svg)

У панели на Flex два окна. Первое прибавляет 7, затем 5 и показывает 12. Во втором окне счётчик по-прежнему должен начинаться с нуля. За первые шесть уроков мы прочитаем описание расширения AIR, напишем счётчик на C, примем уведомление и отзовём сохранённую Function. Из кода уроков 3–6 получится одна программа. В [седьмом уроке](fre-c-bytes.ru.md) изменим ByteArray из C. В [уроке 8](fre-c-bitmap.ru.md) изменим растр BitmapData. В [уроке 9](fre-c-array.ru.md) добавим элемент в Array/Vector.

## Что здесь относится к AIR

На Flash и Flex интерфейс пишут на ActionScript. В приложении AIR обёртка на ActionScript может получить [ExtensionContext](https://airsdk.dev/reference/actionscript/3.0/flash/external/ExtensionContext.html) по идентификатору расширения, вызвать метод по имени и закрыть контекст. В [пакете .ane](https://airsdk.dev/docs/building/using-native-extensions) лежат описание, библиотека ActionScript и файлы платформ. Сам по себе SWF во Flash Player установить такой пакет не может.

Так выглядел бы вызов в AIR, если расширение с нашим контрактом уже установлено. При отказе метод вернёт null. Освобождаем контекст и в случае исключения.

```actionscript
import flash.external.ExtensionContext;

var c:ExtensionContext =
    ExtensionContext.createExtensionContext("org.flashvm.meter", null);
if (c != null) {
    try {
        trace(c.call("add", 7));
        trace(c.call("add", 5));
    } finally {
        c.dispose();
    }
}
```

## Что запустим во FlashVM

В FlashVM [адаптер FRE](../../flashVM/doc/FRE_ADAPTER.ru.md) поддерживает часть исходного интерфейса AIR на C. Доверенный хост передаёт адрес инициализатора, создаёт контекст и получает Function по имени. Её можно передать [кнопке AS3](external-functions.ru.md). Автоматической привязки класса AIR и загрузки произвольного машинного кода из ANE здесь нет. Одной команды Run Movie в IDE для практикума недостаточно.

Если пишете новый модуль под Lua-подобный интерфейс FlashVM, начните с [собственных расширений на C](native-c-start.ru.md). FRE удобно выбрать, когда уже есть наработки с сигнатурами обработчиков AIR.

## Первый запуск

Понадобятся CMake, компиляторы C и C++ и командная оболочка POSIX. Из корня репозитория соберите [готовый пример](../../flashVM/tests/fre_example.c) в соседнем каталоге. Указанный профиль позволяет обойтись без дополнительных мультимедийных библиотек.

```sh
ROOT="$PWD"
mkdir -p ../fre-lab
cd ../fre-lab
cmake -DFVM_DEFS_FILE="$ROOT/flashVM/cmake/profiles/minimal-jit.defs" \
  -DFVM_BUILD_TESTS=ON -DFVM_BUILD_EXAMPLES=OFF -DFVM_BUILD_STEPCODE=OFF \
  -DFVM_BUILD_MODELIO=OFF -DFVM_BUILD_DESKTOP_FRONTEND=OFF "$ROOT/flashVM"
cmake --build . --target flashvm_tests_fre_example
./flashvm_tests_fre_example
```

Проверьте строки `count(10, 20) = 2` и `Revoked count returned FVM_NOT_FOUND.` Готовый пример считает аргументы. Наш метод будет накапливать сумму между вызовами. Оставьте каталог сборки для [упражнения с пакетом](fre-c-package.ru.md).

[Дальше](fre-c-package.ru.md)
