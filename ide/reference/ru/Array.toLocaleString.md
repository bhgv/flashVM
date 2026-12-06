# Array.toLocaleString

[English](../en/Array.toLocaleString.md)

Получить строковое представление Array в загруженном ролике FlashVM.

## Синтаксис

```actionscript
values.toLocaleString():String
```

## Результат и ошибки

В загруженном режиме метод наследуется от Object. Он вызывает текущее строковое преобразование получателя и игнорирует аргументы форматирования. Ошибки преобразования передаются вызывающему. Встраиваемый хост без загруженного SWF сохраняет прямой псевдоним `join`.

## Доступность

FlashVM AVM1 в загруженном ролике. Правила наследования и отличие от режима хоста описаны с 0.207.

## Пример

При стандартном преобразовании Array выводит `6,7`.

```actionscript
var pair = [6, 7];
trace(pair.toLocaleString());
```

[Array.toString](Array.toString.md) · [Array.join](Array.join.md) · [Руководство по реализации](../../../flashVM/doc/ARRAY_LEGACY_LOCALE.md) · [Реализация](../../../flashVM/src/standard/array_generic.cpp)
